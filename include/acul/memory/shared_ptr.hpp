#pragma once

#include "../cstddef.hpp"
#include "../exception/exception.hpp"
#include "../thread.hpp"
#include "alloc.hpp"

namespace acul
{
    namespace detail
    {
        template <class T, class SP> inline void accept_owner(T *p, const SP &sp) noexcept
        {
            if constexpr (requires { p->_internal_accept_owner(sp); }) p->_internal_accept_owner(sp);
        }

        struct local_count_traits
        {
            using counter = size_t;
            static size_t load(const counter &n) noexcept { return n; }
            static void retain(counter &n) noexcept { ++n; }
            static size_t drop(counter &n) noexcept { return --n; }
            static bool try_retain(counter &n) noexcept
            {
                if (!n) return false;
                ++n;
                return true;
            }
        };

        struct atomic_count_traits
        {
            using counter = atomic<size_t>;
            static size_t load(const counter &n) noexcept { return n.load(memory_order_relaxed); }
            static void retain(counter &n) noexcept { n.fetch_add(1, memory_order_relaxed); }
            static size_t drop(counter &n) noexcept { return n.fetch_sub(1, memory_order_acq_rel) - 1; }
            static bool try_retain(counter &n) noexcept
            {
                auto count = load(n);
                while (count)
                    if (n.compare_exchange_weak(count, count + 1, memory_order_acquire, memory_order_relaxed))
                        return true;
                return false;
            }
        };

        template <class Traits> struct mem_control_block
        {
            using traits = Traits;
            typename Traits::counter owners{1};
            typename Traits::counter observers{1}; // Includes one reference while the object is alive.
            void *allocation;
            void (*dispose)(mem_control_block *);

            size_t strong_count() const { return Traits::load(owners); }
            bool try_retain_owner() { return Traits::try_retain(owners); }
            void increment_strong() { Traits::retain(owners); }
            void increment_weak() { Traits::retain(observers); }
            size_t decrement_strong() { return Traits::drop(owners); }
            size_t decrement_weak() { return Traits::drop(observers); }
        };

        template <typename T, typename Alloc, class Block> class weak_ptr_base;

        template <typename T, typename Alloc, class Block> class shared_ptr_base
        {
        public:
            using value_type = remove_extent_t<T>;
            using element_type = value_type;
            using pointer = value_type *;
            using size_type = size_t;
            using allocator = typename Alloc::template rebind<value_type>::other;
            using block_allocator = typename Alloc::template rebind<byte>::other;

        private:
            Block *_ctrl;
            value_type *_data;

            void release() noexcept
            {
                if (_ctrl && _ctrl->decrement_strong() == 0)
                {
                    _ctrl->dispose(_ctrl);
                    if (_ctrl->decrement_weak() == 0) block_allocator::deallocate((byte *)_ctrl, 1);
                    _ctrl = nullptr;
                    _data = nullptr;
                }
            }

            template <class Mode, typename U, typename... Args>
            friend shared_ptr_base<U, mem_allocator<U>, Mode> make_shared_impl(Args &&...args);

            template <typename U, typename Au, class> friend class shared_ptr_base;

            template <typename U, typename Au, class> friend class weak_ptr_base;

        public:
            shared_ptr_base() : _ctrl(nullptr), _data(nullptr) {}

            shared_ptr_base(nullptr_t) : _ctrl(nullptr), _data(nullptr) {}

            template <typename U = T, acul::enable_if_t<is_array_v<U>, int> = 0> explicit shared_ptr_base(size_t size)
            {
                static_assert(is_trivially_constructible_v<value_type>,
                              "Only trivially constructible arrays supported");
                constexpr size_t overhead = sizeof(Block) + alignof(value_type) - 1;
                if (size > (numeric_limits<size_t>::max() - overhead) / sizeof(value_type)) throw std::bad_alloc();
                const size_t block_size = sizeof(Block) + alignof(value_type) - 1 + sizeof(value_type) * size;
                _ctrl = (Block *)block_allocator::allocate(block_size);
                if (!_ctrl) throw bad_alloc(block_size);
                ::new (_ctrl) Block{};
                _data =
                    reinterpret_cast<value_type *>(align_up_ptr((byte *)_ctrl + sizeof(Block), alignof(value_type)));
                _ctrl->allocation = _data;
                _ctrl->dispose = [](Block *) {};
            }

            explicit shared_ptr_base(pointer ptr) : _ctrl(nullptr), _data(ptr)
            {
                if (!ptr) return;
                _ctrl = (Block *)block_allocator::allocate(sizeof(Block));
                if (!_ctrl) throw bad_alloc(sizeof(Block));
                ::new (_ctrl) Block{};
                _ctrl->allocation = ptr;
                _ctrl->dispose = [](Block *ctrl) {
                    auto *object = static_cast<pointer>(ctrl->allocation);
                    void *base = object;
                    if constexpr (is_polymorphic_v<value_type>) base = dynamic_cast<void *>(object);
                    allocator::destroy(object);
                    allocator::deallocate(static_cast<pointer>(base), 1);
                };
                detail::accept_owner(ptr, *this);
            }

            shared_ptr_base(const shared_ptr_base &other) noexcept : _ctrl(other._ctrl), _data(other._data)
            {
                if (_ctrl) _ctrl->increment_strong();
            }

            template <typename U, typename Au>
            shared_ptr_base(const shared_ptr_base<U, Au, Block> &other) noexcept
                : _ctrl(other._ctrl), _data(other._data)
            {
                if (_ctrl) _ctrl->increment_strong();
            }

            shared_ptr_base(shared_ptr_base &&other) noexcept : _ctrl(other._ctrl), _data(other._data)
            {
                other._ctrl = nullptr;
                other._data = nullptr;
            }

            template <typename U, typename Au>
            shared_ptr_base(const shared_ptr_base<U, Au, Block> &other, pointer ptr) noexcept
                : _ctrl(other._ctrl), _data(ptr)
            {
                if (_ctrl) _ctrl->increment_strong();
            }

            template <typename U, typename Au>
            explicit shared_ptr_base(const weak_ptr_base<U, Au, Block> &weak) noexcept : _ctrl(nullptr), _data(nullptr)
            {
                if (weak._ctrl && weak._ctrl->try_retain_owner())
                {
                    _ctrl = weak._ctrl;
                    _data = weak._data;
                }
            }

            shared_ptr_base &operator=(const shared_ptr_base &other) noexcept
            {
                if (this != &other)
                {
                    release();
                    _ctrl = other._ctrl;
                    if (_ctrl) _ctrl->increment_strong();
                    _data = other._data;
                }
                return *this;
            }

            shared_ptr_base &operator=(nullptr_t) noexcept
            {
                release();
                _ctrl = nullptr;
                _data = nullptr;
                return *this;
            }

            shared_ptr_base &operator=(shared_ptr_base &&other) noexcept
            {
                if (this != &other)
                {
                    release();
                    _ctrl = other._ctrl;
                    other._ctrl = nullptr;
                    _data = other._data;
                    other._data = nullptr;
                }
                return *this;
            }

            ~shared_ptr_base() { release(); }

            void reset() noexcept
            {
                release();
                _ctrl = nullptr;
                _data = nullptr;
            }

            template <typename U = T> acul::enable_if_t<!acul::is_void_v<T>, U> &operator*() { return *_data; }

            template <typename U = T> acul::enable_if_t<!acul::is_void_v<T>, U> &operator*() const { return *_data; }

            pointer operator->() noexcept { return _data; }
            pointer operator->() const noexcept { return _data; }
            pointer get() noexcept { return _data; }
            pointer get() const noexcept { return _data; }
            explicit operator bool() const { return _ctrl != nullptr; }
            bool operator==(const shared_ptr_base &other) const noexcept { return _data == other._data; }
            bool operator==(nullptr_t) const noexcept { return _data == nullptr; }
            bool operator!=(nullptr_t) const noexcept { return _data != nullptr; }

            size_type use_count() const { return _ctrl ? _ctrl->strong_count() : 0; }
        };

        template <class Block, typename T, typename... Args>
        shared_ptr_base<T, mem_allocator<T>, Block> make_shared_impl(Args &&...args)
        {
            shared_ptr_base<T, mem_allocator<T>, Block> result;
            const size_t block_size = sizeof(Block) + alignof(T) - 1 + sizeof(T);
            result._ctrl = (Block *)mem_allocator<byte>::allocate(block_size);
            if (!result._ctrl) throw bad_alloc(block_size);
            ::new (result._ctrl) Block{};
            result._data = reinterpret_cast<T *>(align_up_ptr((byte *)result._ctrl + sizeof(Block), alignof(T)));
            result._ctrl->allocation = const_cast<remove_const_t<T> *>(result._data);
            result._ctrl->dispose = [](Block *) {};
            if constexpr (!is_trivially_constructible_v<T> || has_args<Args...>())
                mem_allocator<T>::construct(result._data, acul::forward<Args>(args)...);
            result._ctrl->dispose = [](Block *ctrl) { mem_allocator<T>::destroy(static_cast<T *>(ctrl->allocation)); };
            detail::accept_owner(result._data, result);
            return result;
        }

        template <typename T, typename Alloc, class Block> class weak_ptr_base
        {
            Block *_ctrl;
            T *_data;
            using block_allocator = typename Alloc::template rebind<byte>::other;

            template <typename U, typename Au, class> friend class shared_ptr_base;

            void release() noexcept
            {
                if (_ctrl && _ctrl->decrement_weak() == 0)
                    block_allocator::deallocate(reinterpret_cast<byte *>(_ctrl), 1);
            }

        public:
            weak_ptr_base() : _ctrl(nullptr), _data(nullptr) {}

            template <typename U, typename Au>
                requires is_convertible_v<U *, T *>
            weak_ptr_base(const shared_ptr_base<U, Au, Block> &ptr) noexcept : _ctrl(ptr._ctrl), _data(ptr._data)
            {
                if (_ctrl) _ctrl->increment_weak();
            }

            template <typename, typename, class> friend class weak_ptr_base;

            template <typename U, typename Au>
                requires is_same_v<T, const U>
            weak_ptr_base(const weak_ptr_base<U, Au, Block> &other) noexcept : _ctrl(other._ctrl), _data(other._data)
            {
                if (_ctrl) _ctrl->increment_weak();
            }

            weak_ptr_base(const weak_ptr_base &other) : _ctrl(other._ctrl), _data(other._data)
            {
                if (_ctrl) _ctrl->increment_weak();
            }

            weak_ptr_base &operator=(const weak_ptr_base &other)
            {
                if (this != &other)
                {
                    release();
                    _ctrl = other._ctrl;
                    _data = other._data;
                    if (_ctrl) _ctrl->increment_weak();
                }
                return *this;
            }

            ~weak_ptr_base() { release(); }

            auto lock() const noexcept
            {
                return shared_ptr_base<T, typename Alloc::template rebind<T>::other, Block>(*this);
            }

            bool expired() const { return !_ctrl || _ctrl->strong_count() == 0; }
        };

        template <bool Atomic>
        using shared_control_block = mem_control_block<conditional_t<Atomic, atomic_count_traits, local_count_traits>>;

        template <class T, class Alloc, class Block>
        using rebind_shared_ptr = shared_ptr_base<T, typename Alloc::template rebind<T>::other, Block>;

        template <class T, class Alloc, class Block> class enable_shared_from_this_base
        {
            using weak_type = weak_ptr_base<T, typename Alloc::template rebind<byte>::other, Block>;
            mutable weak_type _weak_this;

            template <class U, class Au>
            void _internal_accept_owner(const shared_ptr_base<U, Au, Block> &owner) const noexcept
            {
                if (_weak_this.expired()) _weak_this = owner;
            }

            template <class P, class SP> friend void accept_owner(P *, const SP &) noexcept;

        protected:
            enable_shared_from_this_base() noexcept = default;
            // Each object keeps its own association with its control block.
            enable_shared_from_this_base(const enable_shared_from_this_base &) noexcept {}
            enable_shared_from_this_base &operator=(const enable_shared_from_this_base &) noexcept { return *this; }
            ~enable_shared_from_this_base() = default;

        public:
            shared_ptr_base<T, Alloc, Block> shared_from_this() noexcept { return _weak_this.lock(); }

            auto shared_from_this() const noexcept { return rebind_shared_ptr<const T, Alloc, Block>(_weak_this); }

            weak_type weak_from_this() noexcept { return _weak_this; }

            auto weak_from_this() const noexcept
            {
                return weak_ptr_base<const T, typename Alloc::template rebind<byte>::other, Block>(_weak_this);
            }
        };
    } // namespace detail

    template <typename T, typename Alloc = mem_allocator<T>, bool Atomic = false>
    using shared_ptr = detail::shared_ptr_base<T, Alloc, detail::shared_control_block<Atomic>>;

    template <typename T, typename Alloc = mem_allocator<byte>, bool Atomic = false>
    using weak_ptr = detail::weak_ptr_base<T, Alloc, detail::shared_control_block<Atomic>>;

    template <typename T, typename Alloc = mem_allocator<T>> using atomic_shared_ptr = shared_ptr<T, Alloc, true>;

    template <typename T> using atomic_weak_ptr = weak_ptr<T, mem_allocator<byte>, true>;

    template <typename T, typename Alloc = mem_allocator<T>, bool Atomic = false>
    using enable_shared_from_this =
        detail::enable_shared_from_this_base<T, Alloc, detail::shared_control_block<Atomic>>;

    template <typename T, typename Alloc = mem_allocator<T>>
    using enable_atomic_shared_from_this = enable_shared_from_this<T, Alloc, true>;

    template <typename T, typename... Args> shared_ptr<T> make_shared(Args &&...args)
    {
        return detail::make_shared_impl<detail::shared_control_block<false>, T>(acul::forward<Args>(args)...);
    }

    template <typename T, typename... Args> atomic_shared_ptr<T> make_atomic_shared(Args &&...args)
    {
        return detail::make_shared_impl<detail::shared_control_block<true>, T>(acul::forward<Args>(args)...);
    }

    template <class To, class From, class Alloc, class Block>
    inline auto dynamic_pointer_cast(const detail::shared_ptr_base<From, Alloc, Block> &from) noexcept
    {
        using result = detail::rebind_shared_ptr<To, Alloc, Block>;
        auto *ptr = dynamic_cast<typename result::pointer>(from.get());
        return ptr ? result(from, ptr) : result{};
    }

    template <class To, class From, class Alloc, class Block>
    inline auto static_pointer_cast(const detail::shared_ptr_base<From, Alloc, Block> &from) noexcept
    {
        using result = detail::rebind_shared_ptr<To, Alloc, Block>;
        return result(from, static_cast<typename result::pointer>(from.get()));
    }

    template <class To, class From, class Alloc, class Block>
    inline auto reinterpret_pointer_cast(const detail::shared_ptr_base<From, Alloc, Block> &from) noexcept
    {
        using result = detail::rebind_shared_ptr<To, Alloc, Block>;
        return result(from, reinterpret_cast<typename result::pointer>(from.get()));
    }

    template <class To, class From, class Alloc, class Block>
    inline auto const_pointer_cast(const detail::shared_ptr_base<From, Alloc, Block> &from) noexcept
    {
        using result = detail::rebind_shared_ptr<To, Alloc, Block>;
        return result(from, const_cast<typename result::pointer>(from.get()));
    }

    // Reports reachable memory per owner. Shared allocations may be counted by multiple owners.
    template <typename T, typename Alloc, typename Block>
    size_t memory_usage_of(memory_usage_tag, const detail::shared_ptr_base<T, Alloc, Block> &ptr)
    {
        if (!ptr) return sizeof(ptr);
        if constexpr (is_void_v<T> || is_array_v<T>) return sizeof(ptr) + sizeof(Block);
        else return sizeof(ptr) + sizeof(Block) + get_memory_usage(*ptr);
    }

} // namespace acul

#pragma once

#include "type_traits.hpp"
#include "utility.hpp"

namespace acul
{
    template <typename T, typename = void> struct has_flag_bitmask : false_type
    {
    };

    template <typename T> struct has_flag_bitmask<T, void_t<typename T::flag_bitmask>> : true_type
    {
    };

    template <typename BitType, typename = void> class flags;

    namespace detail
    {
        template <typename T> inline constexpr bool is_flags_storage = false;
        template <typename T, typename U> inline constexpr bool is_flags_storage<flags<T, U>> = true;
    } // namespace detail

    template <typename BitType> using is_flags =
        enable_if_t<has_flag_bitmask<BitType>::value && !detail::is_flags_storage<BitType>>;

    namespace detail
    {
        template <typename T> using registered_flags_t = decltype(enum_flags_type(declval<T>()));

        template <typename T>
        concept registered_flag_mask =
            requires { typename registered_flags_t<T>; } && is_same_v<T, registered_flags_t<T>>;
    } // namespace detail

    template <typename BitType> constexpr underlying_type_t<typename BitType::enum_type> compute_all_flags() noexcept
    {
        using mask_t = underlying_type_t<typename BitType::enum_type>;
        using unsigned_mask_t = make_unsigned_t<mask_t>;
        return static_cast<mask_t>(~unsigned_mask_t{0});
    }

    template <typename BitType,
              typename = enable_if_t<has_flag_bitmask<BitType>::value || detail::registered_flag_mask<BitType>>>
    struct flag_traits
    {
        using enum_type = typename BitType::enum_type;
        using mask_t = underlying_type_t<enum_type>;

        static constexpr enum_type all_flags = static_cast<enum_type>(compute_all_flags<BitType>());
    };

    template <typename BitType, typename> class flags : public BitType
    {
    public:
        using enum_type = typename BitType::enum_type;
        using mask_t = typename acul::underlying_type_t<enum_type>;

        constexpr flags() noexcept : _mask(0) {}
        constexpr flags(BitType bit) noexcept : _mask(static_cast<mask_t>(bit)) {}
        constexpr flags(enum_type bit) noexcept : _mask(static_cast<mask_t>(bit)) {}
        explicit(!has_flag_bitmask<BitType>::value) constexpr flags(mask_t value) noexcept : _mask(value) {}

        template <typename T>
            requires(has_flag_bitmask<BitType>::value && is_same_v<T, flags>)
        constexpr flags operator&(const T &rhs) const noexcept
        {
            return flags(_mask & rhs._mask);
        }

        template <typename T>
            requires(has_flag_bitmask<BitType>::value && is_same_v<T, flags>)
        constexpr flags operator|(const T &rhs) const noexcept
        {
            return flags(_mask | rhs._mask);
        }

        constexpr flags operator^(flags const &rhs) const noexcept { return flags(_mask ^ rhs._mask); }
        constexpr flags operator~() const noexcept { return flags(compute_all_flags<BitType>() ^ _mask); }

        constexpr flags &operator|=(flags const &rhs) noexcept
        {
            _mask |= rhs._mask;
            return *this;
        }
        constexpr flags &operator&=(flags const &rhs) noexcept
        {
            _mask &= rhs._mask;
            return *this;
        }
        constexpr flags &operator^=(flags const &rhs) noexcept
        {
            _mask ^= rhs._mask;
            return *this;
        }

        // Test for any matching bit. Bitwise operators always preserve the mask.
        constexpr bool has(enum_type bits) const noexcept { return has(static_cast<mask_t>(bits)); }
        constexpr bool has(mask_t bits) const noexcept { return (_mask & bits) != 0; }

        constexpr operator mask_t() const noexcept { return _mask; }

    private:
        mask_t _mask;
    };

} // namespace acul

template <typename BitType, typename = acul::is_flags<BitType>>
constexpr acul::flags<BitType> operator&(BitType bit, acul::flags<BitType> const &flags) noexcept
{
    return flags.operator&(bit);
}

template <typename BitType, typename = acul::is_flags<BitType>>
constexpr acul::flags<BitType> operator|(BitType bit, acul::flags<BitType> const &flags) noexcept
{
    return flags.operator|(bit);
}

template <typename BitType, typename = acul::is_flags<BitType>>
constexpr acul::flags<BitType> operator^(BitType bit, acul::flags<BitType> const &flags) noexcept
{
    return flags.operator^(bit);
}

// bitwise operators on BitType
template <typename BitType, typename = acul::is_flags<BitType>>
inline constexpr acul::flags<BitType> operator&(BitType lhs, BitType rhs) noexcept
{
    return acul::flags<BitType>(lhs) & rhs;
}

template <typename BitType, typename = acul::is_flags<BitType>>
inline constexpr acul::flags<BitType> operator|(BitType lhs, BitType rhs) noexcept
{
    return acul::flags<BitType>(lhs) | rhs;
}

template <typename BitType, typename = acul::is_flags<BitType>>
inline constexpr acul::flags<BitType> operator^(BitType lhs, BitType rhs) noexcept
{
    return acul::flags<BitType>(lhs) ^ rhs;
}

template <typename BitType, typename = acul::is_flags<BitType>>
inline constexpr acul::flags<BitType> operator~(BitType bit) noexcept
{
    return ~(acul::flags<BitType>(bit));
}

template <typename BitType, typename = acul::is_flags<BitType>>
inline constexpr acul::flags<BitType> operator&(acul::flags<BitType> const &flags, BitType bit) noexcept
{
    using mask_t = typename acul::flags<BitType>::mask_t;
    return acul::flags<BitType>(static_cast<mask_t>(flags) & static_cast<mask_t>(bit));
}

namespace acul
{
    namespace detail
    {
        template <typename L, typename R>
        concept compatible_flags = requires {
            typename registered_flags_t<L>;
            typename registered_flags_t<R>;
        } && is_same_v<registered_flags_t<L>, registered_flags_t<R>>;
    } // namespace detail

    template <typename L, typename R>
        requires detail::compatible_flags<L, R>
    constexpr auto operator|(L lhs, R rhs) noexcept
    {
        using flags_type = detail::registered_flags_t<L>;
        using mask_t = typename flags_type::mask_t;
        return flags_type(static_cast<mask_t>(static_cast<mask_t>(lhs) | static_cast<mask_t>(rhs)));
    }

    template <typename L, typename R>
        requires detail::compatible_flags<L, R>
    constexpr auto operator&(L lhs, R rhs) noexcept
    {
        using flags_type = detail::registered_flags_t<L>;
        using mask_t = typename flags_type::mask_t;
        const auto mask = static_cast<mask_t>(static_cast<mask_t>(lhs) & static_cast<mask_t>(rhs));
        return flags_type(mask);
    }

    template <typename L, typename R>
        requires detail::compatible_flags<L, R>
    constexpr auto operator^(L lhs, R rhs) noexcept
    {
        using flags_type = detail::registered_flags_t<L>;
        using mask_t = typename flags_type::mask_t;
        return flags_type(static_cast<mask_t>(static_cast<mask_t>(lhs) ^ static_cast<mask_t>(rhs)));
    }

    template <typename T>
        requires requires { typename detail::registered_flags_t<T>; }
    constexpr auto operator~(T value) noexcept
    {
        using flags_type = detail::registered_flags_t<T>;
        using mask_t = typename flags_type::mask_t;
        return flags_type(static_cast<mask_t>(~static_cast<mask_t>(value)));
    }

    template <typename L, typename R>
        requires detail::compatible_flags<L, R> && is_same_v<L, detail::registered_flags_t<L>>
    constexpr L &operator|=(L &lhs, R rhs) noexcept
    {
        lhs = lhs | rhs;
        return lhs;
    }

    template <typename L, typename R>
        requires detail::compatible_flags<L, R> && is_same_v<L, detail::registered_flags_t<L>>
    constexpr L &operator&=(L &lhs, R rhs) noexcept
    {
        lhs = lhs & L(rhs);
        return lhs;
    }

    template <typename L, typename R>
        requires detail::compatible_flags<L, R> && is_same_v<L, detail::registered_flags_t<L>>
    constexpr L &operator^=(L &lhs, R rhs) noexcept
    {
        lhs = lhs ^ rhs;
        return lhs;
    }
} // namespace acul

// For a nested mask, declare the type in its class and register its qualified name
// in the enclosing namespace before defining functions that combine its bits.
#define ACUL_DECLARE_ENUM_FLAGS(name)             \
    struct name : ::acul::flags<name##_scope>     \
    {                                             \
        using ::acul::flags<name##_scope>::flags; \
    }

#define ACUL_REGISTER_ENUM_FLAGS(name)                                                                    \
    auto enum_flags_type(name)->name;                                                                     \
    auto enum_flags_type(name::enum_type)->name;                                                          \
    using ::acul::operator|, ::acul::operator&, ::acul::operator^, ::acul::operator~, ::acul::operator|=, \
        ::acul::operator&=, ::acul::operator^=

#define ACUL_ENUM_FLAGS(name)      \
    ACUL_DECLARE_ENUM_FLAGS(name); \
    ACUL_REGISTER_ENUM_FLAGS(name)

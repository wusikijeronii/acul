#include <acul/assert.hpp>
#include <acul/barrier.hpp>
#include <acul/memory/shared_ptr.hpp>
#include <acul/memory/unique_ptr.hpp>
#include <acul/thread.hpp>
#include <acul/utility.hpp>

struct Dummy
{
    int value = 42;
};

struct PolymorphicStorage
{
    virtual ~PolymorphicStorage() = default;
};

struct PolymorphicView
{
    virtual ~PolymorphicView() = default;
};

struct AliasedDummy final : PolymorphicStorage, PolymorphicView
{
    explicit AliasedDummy(bool &destroyed) : destroyed(destroyed) {}
    ~AliasedDummy() override { destroyed = true; }

    bool &destroyed;
};

void test_shared_ptr()
{
    auto p1 = acul::make_shared<Dummy>();
    ACUL_ASSERT(p1);
    ACUL_ASSERT(p1->value == 42);

    auto p2 = p1;
    ACUL_ASSERT(p1.use_count() == 2);
    ACUL_ASSERT(p2.use_count() == 2);

    auto p3 = acul::move(p2);
    ACUL_ASSERT(p1.use_count() == 2);
    ACUL_ASSERT(p2 == nullptr);

    p1.reset();
    ACUL_ASSERT(p3.use_count() == 1);

    p3.reset();

    bool destroyed = false;
    auto *raw = acul::alloc<AliasedDummy>(destroyed);
    acul::shared_ptr<PolymorphicStorage> storage(static_cast<PolymorphicStorage *>(raw));
    auto concrete = acul::static_pointer_cast<AliasedDummy>(storage);
    acul::shared_ptr<PolymorphicView> view = concrete;
    storage.reset();
    concrete.reset();
    ACUL_ASSERT(!destroyed);
    view.reset();
    ACUL_ASSERT(destroyed);

    destroyed = false;
    auto owned = acul::make_shared<AliasedDummy>(destroyed);
    auto *expected_storage = static_cast<PolymorphicStorage *>(owned.get());
    auto *expected_view = static_cast<PolymorphicView *>(owned.get());
    acul::shared_ptr<PolymorphicStorage> owned_storage = owned;
    acul::shared_ptr<PolymorphicView> owned_view = owned;
    ACUL_ASSERT(owned_storage.get() == expected_storage);
    ACUL_ASSERT(owned_view.get() == expected_view);
    ACUL_ASSERT(static_cast<void *>(owned_storage.get()) != static_cast<void *>(owned_view.get()));
    owned.reset();
    owned_storage.reset();
    ACUL_ASSERT(!destroyed);
    owned_view.reset();
    ACUL_ASSERT(destroyed);

    destroyed = false;
    raw = acul::alloc<AliasedDummy>(destroyed);
    acul::shared_ptr<PolymorphicView> external_view(static_cast<PolymorphicView *>(raw));
    external_view.reset();
    ACUL_ASSERT(destroyed);

    destroyed = false;
    acul::shared_ptr<PolymorphicView> assigned_view;
    {
        auto concrete_owner = acul::make_shared<AliasedDummy>(destroyed);
        assigned_view = concrete_owner;
        ACUL_ASSERT(concrete_owner.use_count() == 2u);
    }
    ACUL_ASSERT(!destroyed);
    assigned_view.reset();
    ACUL_ASSERT(destroyed);
}

void test_weak_ptr()
{
    acul::weak_ptr<Dummy> wp;
    {
        acul::shared_ptr<Dummy> sp = acul::make_shared<Dummy>();
        wp = sp;

        ACUL_ASSERT(!wp.expired());

        auto locked = wp.lock();
        ACUL_ASSERT(locked);
        ACUL_ASSERT(locked->value == 42);

        sp.reset();
    }
    ACUL_ASSERT(wp.expired());
    ACUL_ASSERT(!wp.lock());
}

struct ComplexDummy
{
    int a;
    float b;

    ComplexDummy(int a_, float b_) : a(a_), b(b_) {}
};

void test_unique_ptr()
{
    acul::unique_ptr<Dummy> uptr(acul::alloc<Dummy>());
    ACUL_ASSERT(uptr);
    ACUL_ASSERT(uptr->value == 42);

    auto raw = uptr.get();
    ACUL_ASSERT(raw != nullptr);

    acul::unique_ptr<Dummy> moved = acul::move(uptr);
    ACUL_ASSERT(!uptr);
    ACUL_ASSERT(moved);
    ACUL_ASSERT(moved.get() == raw);

    moved.reset();
    ACUL_ASSERT(!moved);

    // Non-Trivial
    auto uptr2 = acul::make_unique<ComplexDummy>(5, 3.14f);
    ACUL_ASSERT(uptr2);
    ACUL_ASSERT(uptr2->a == 5);
    ACUL_ASSERT(uptr2->b == 3.14f);
}

void test_alloc_release()
{
    Dummy *obj = acul::alloc<Dummy>();
    ACUL_ASSERT(obj);
    ACUL_ASSERT(obj->value == 42);

    acul::release(obj);
}

void test_alloc_array_release()
{
    Dummy *arr = acul::alloc_n<Dummy>(10);
    ACUL_ASSERT(arr);

    for (int i = 0; i < 10; ++i) ACUL_ASSERT(arr[i].value == 42);

    acul::release(arr);
}

static void test_atomic_ownership()
{
    struct Owner
    {
        acul::atomic<unsigned> &destructions;
        int value = 17;
        explicit Owner(acul::atomic<unsigned> &count) : destructions(count) {}
        ~Owner() { ++destructions; }
    };
    acul::atomic<unsigned> destructions{0};
    auto owner = acul::make_atomic_shared<Owner>(destructions);
    acul::atomic_shared_ptr<int> alias(owner, &owner->value);
    acul::atomic_weak_ptr<int> observer(alias);
    acul::barrier start(3);
    auto release = [&start, observer](acul::atomic_shared_ptr<int> handle) {
        start.arrive_and_wait();
        for (int i = 0; i < 1000; ++i)
        {
            auto retained = observer.lock();
            ACUL_ASSERT(retained && *retained == 17);
        }
        handle.reset();
        if (auto retained = observer.lock()) ACUL_ASSERT(*retained == 17);
    };
    acul::thread first(release, alias), second(release, alias);
    owner.reset();
    alias.reset();
    start.arrive_and_wait();
    first.join();
    second.join();
    ACUL_ASSERT(!observer.lock() && destructions == 1);
}

void test_memory()
{
    test_atomic_ownership();
    bool destroyed = false;
    auto owner = acul::make_shared<AliasedDummy>(destroyed);
    acul::shared_ptr<bool> alias(owner, &owner->destroyed);
    owner.reset();
    ACUL_ASSERT(!destroyed);
    alias.reset();
    ACUL_ASSERT(destroyed);

    using allocator = acul::mem_allocator<int>;
    ACUL_ASSERT(!allocator::allocate(allocator::max_size() + 1));
    auto *p = allocator::allocate(1);
    ACUL_ASSERT(p);
    *p = 17;
    ACUL_ASSERT(!allocator::reallocate(p, allocator::max_size() + 1));
    p = allocator::reallocate(p, 3);
    ACUL_ASSERT(p && *p == 17);
    allocator::deallocate(p);
    test_shared_ptr();
    test_weak_ptr();
    test_unique_ptr();
    test_alloc_release();
    test_alloc_array_release();
}

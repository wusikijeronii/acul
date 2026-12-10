#include <acul/algorithm.hpp>
#include <acul/assert.hpp>
#include <acul/utility.hpp>
#include <acul/vector.hpp>

void test_vector_basic()
{
    acul::vector<int> v;
    ACUL_ASSERT(v.empty());
    ACUL_ASSERT(v.size() == 0);

    v.push_back(1);
    v.push_back(2);
    v.push_back(3);

    ACUL_ASSERT(!v.empty());
    ACUL_ASSERT(v.size() == 3);
    ACUL_ASSERT(v[0] == 1);
    ACUL_ASSERT(v[1] == 2);
    ACUL_ASSERT(v[2] == 3);

    v.clear();
    ACUL_ASSERT(v.empty());
    ACUL_ASSERT(v.size() == 0);

    acul::vector<uint32_t> v2(10, 7);
    ACUL_ASSERT(v2.size() == 10);
    ACUL_ASSERT(v2[0] == 7);
}

void test_vector_resize_reserve()
{
    acul::vector<int> v;
    v.reserve(10);
    ACUL_ASSERT(v.capacity() >= 10);
    ACUL_ASSERT(v.size() == 0);

    v.resize(5);
    ACUL_ASSERT(v.size() == 5);

    v[2] = 42;
    ACUL_ASSERT(v[2] == 42);

    v.resize(2);
    ACUL_ASSERT(v.size() == 2);
}

void test_vector_copy_move_assign()
{
    acul::vector<int> v1;
    v1.push_back(100);
    v1.push_back(200);

    // Copy
    acul::vector<int> v2 = v1;
    ACUL_ASSERT(v2.size() == 2);
    ACUL_ASSERT(v2[0] == 100);
    ACUL_ASSERT(v2[1] == 200);

    // Assign
    acul::vector<int> v3;
    v3 = v2;
    ACUL_ASSERT(v3.size() == 2);
    ACUL_ASSERT(v3[0] == 100);
    ACUL_ASSERT(v3[1] == 200);

    // Move
    acul::vector<int> v4 = acul::move(v1);
    ACUL_ASSERT(v4.size() == 2);
    ACUL_ASSERT(v4[0] == 100);
    ACUL_ASSERT(v4[1] == 200);
    ACUL_ASSERT(v1.empty() || v1.size() == 0);

    // Assign move
    acul::vector<int> v5;
    v5 = acul::move(v2);
    ACUL_ASSERT(v5.size() == 2);
    ACUL_ASSERT(v5[0] == 100);
    ACUL_ASSERT(v5[1] == 200);
    ACUL_ASSERT(v2.empty() || v2.size() == 0);
}

void test_vector_release()
{
    {
        acul::vector<int> v;
        v.push_back(7);
        v.push_back(8);
        v.push_back(9);

        int *raw = v.release();
        ACUL_ASSERT(raw != nullptr);

        ACUL_ASSERT(v.empty());
        ACUL_ASSERT(v.size() == 0);

        ACUL_ASSERT(raw[0] == 7);
        ACUL_ASSERT(raw[1] == 8);
        ACUL_ASSERT(raw[2] == 9);

        acul::release(raw);
    }

    {
        acul::vector<int> v;
        int *raw = v.release();
        ACUL_ASSERT(raw == nullptr);
        ACUL_ASSERT(v.empty());
        ACUL_ASSERT(v.size() == 0);
    }
}

void test_vector_front_back()
{
    acul::vector<int> v;
    v.push_back(5);
    v.push_back(10);
    v.push_back(15);

    ACUL_ASSERT(v.front() == 5);
    ACUL_ASSERT(v.back() == 15);

    v.front() = 1;
    v.back() = 99;

    ACUL_ASSERT(v.front() == 1);
    ACUL_ASSERT(v.back() == 99);
}

void test_vector_insert_erase()
{
    acul::vector<int> v = {1, 2, 4};

    v.insert(v.begin() + 2, 3);
    ACUL_ASSERT(v.size() == 4);
    ACUL_ASSERT(v[2] == 3);
    ACUL_ASSERT(v[3] == 4);

    v.erase(v.begin() + 1);
    ACUL_ASSERT(v.size() == 3);
    ACUL_ASSERT(v[0] == 1);
    ACUL_ASSERT(v[1] == 3);
    ACUL_ASSERT(v[2] == 4);
}

void test_vector_assign()
{
    acul::vector<int> v;
    v.assign(5, 42);
    ACUL_ASSERT(v.size() == 5);
    for (auto &e : v) ACUL_ASSERT(e == 42);
}

void test_vector_iterators()
{
    acul::vector<int> v(5);
    acul::iota(v.begin(), v.end(), 10);

    // Check construct
    acul::vector<int> b{v.begin(), v.end()};

    ACUL_ASSERT(acul::find(v.begin(), v.end(), 12) != v.end());
    ACUL_ASSERT(acul::find(v.begin(), v.end(), 999) == v.end());

    auto it = acul::find_if(v.begin(), v.end(), [](int x) { return x > 12; });
    ACUL_ASSERT(it != v.end());
    ACUL_ASSERT(*it == 13);
}

void test_vector()
{
    acul::vector<int> values{4, 7};
    const auto capacity = values.capacity();
    try
    {
        values.reserve(acul::mem_allocator<int>::max_size() + 1);
        ACUL_ASSERT(false);
    }
    catch (const acul::bad_alloc &)
    {
    }
    ACUL_ASSERT(values.capacity() == capacity && values.size() == 2 && values[1] == 7);
    values.push_back(9);
    ACUL_ASSERT(values.back() == 9);
    test_vector_basic();
    test_vector_resize_reserve();
    test_vector_copy_move_assign();
    test_vector_release();
    test_vector_front_back();
    test_vector_insert_erase();
    test_vector_assign();
    test_vector_iterators();
}

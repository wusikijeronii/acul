#pragma once

#include <acul/assert.hpp>

template <typename T> void test_hashset_basic()
{
    T s(8);
    ACUL_ASSERT(s.empty());
    ACUL_ASSERT(s.size() == 0);

    auto r1 = s.emplace(10);
    ACUL_ASSERT(r1.second == true);
    ACUL_ASSERT(*r1.first == 10);
    ACUL_ASSERT(!s.empty());
    ACUL_ASSERT(s.size() == 1);
    ACUL_ASSERT(s.contains(10));

    auto r2 = s.emplace(10);
    ACUL_ASSERT(r2.second == false);
    ACUL_ASSERT(s.size() == 1);
    ACUL_ASSERT(s.contains(10));

    ACUL_ASSERT(s.erase(10) == true);
    ACUL_ASSERT(!s.contains(10));
    ACUL_ASSERT(s.size() == 0);
    ACUL_ASSERT(s.empty());

    ACUL_ASSERT(s.erase(10) == false);
}

template <typename T> void test_hashset_many_inserts_and_reads()
{
    T s(8);
    const int N = 50000;

    for (int i = 0; i < N; ++i)
    {
        if ((i & 1) == 0)
        {
            auto r = s.emplace(i);
            ACUL_ASSERT(r.second == true);
        }
        else (void)s.emplace(i);
    }
    ACUL_ASSERT(s.size() == N);

    for (int i = 0; i < N; ++i)
    {
        ACUL_ASSERT(s.contains(i));
    }

    for (int i = 0; i < N; ++i)
    {
        auto r = s.emplace(i);
        ACUL_ASSERT(r.second == false);
    }
    ACUL_ASSERT(s.size() == N);
}

template <typename T> void test_hashset_iteration()
{
    T s(8);
    for (int i = 0; i < 1000; ++i) (void)s.emplace(i);
    ACUL_ASSERT(s.size() == 1000);

    long long sum_keys = 0;
    size_t count = 0;
    for (auto &k : s)
    {
        sum_keys += k;
        ++count;
    }
    ACUL_ASSERT(count == 1000);

    long long expect_keys = 999LL * 1000 / 2;
    ACUL_ASSERT(sum_keys == expect_keys);
}

template <typename T> void test_hashset_idempotent_emplace()
{
    T s(8);

    for (int i = 0; i < 1000; ++i)
    {
        auto r = s.emplace(42);
        if (i == 0) ACUL_ASSERT(r.second == true);
        else ACUL_ASSERT(r.second == false);
        ACUL_ASSERT(s.contains(42));
        ACUL_ASSERT(s.size() == 1);
    }

    for (int i = 0; i < 1000; ++i) (void)s.emplace(i);
    ACUL_ASSERT(s.size() == 1000);
    for (int i = 0; i < 1000; ++i)
    {
        ACUL_ASSERT(s.contains(i));
    }
}

template <typename T> void test_hashset_erase()
{
    T s(8);
    for (int i = 0; i < 1000; ++i) (void)s.emplace(i);
    ACUL_ASSERT(s.size() == 1000);

    for (int i = 0; i < 1000; i += 2) (void)s.erase(i);

    for (int i = 1; i < 1000; i += 2) ACUL_ASSERT(s.contains(i));
    for (int i = 0; i < 1000; i += 2) ACUL_ASSERT(!s.contains(i));

    for (int i = 0; i < 1000; i += 2)
    {
        auto r = s.emplace(i);
        ACUL_ASSERT(r.second == true);
        ACUL_ASSERT(s.contains(i));
    }
    ACUL_ASSERT(s.size() == 1000);
}
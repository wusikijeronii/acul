#pragma once

#include "memory/alloc.hpp"

#include <atomic>

namespace acul
{
    using std::atomic;
    using std::atomic_bool;
    using std::memory_order_acq_rel;
    using std::memory_order_acquire;
    using std::memory_order_relaxed;
    using std::memory_order_release;

    template <typename T>
    size_t memory_usage_of(memory_usage_tag, const atomic<T> &) { return sizeof(atomic<T>); }

} // namespace acul
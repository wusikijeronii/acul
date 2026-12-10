#pragma once

#include <oneapi/tbb/scalable_allocator.h>
#include <set>
#include "detail/tree_memory_usage.hpp"
#include "functional/utils.hpp"

namespace acul
{
    template <typename T> using set = std::set<T, acul::less<T>, oneapi::tbb::scalable_allocator<T>>;

    template <typename T, typename C, typename Alloc>
    size_t memory_usage_of(memory_usage_tag, const std::set<T, C, Alloc> &value)
    {
        return detail::tree_memory_usage(value);
    }

} // namespace acul
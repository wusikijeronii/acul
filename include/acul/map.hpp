#pragma once

#include <map>
#include <oneapi/tbb/scalable_allocator.h>
#include "detail/tree_memory_usage.hpp"
#include "functional/utils.hpp"

namespace acul
{
    template <typename K, typename V, typename C = acul::less<K>> using map =
        std::map<K, V, C, oneapi::tbb::scalable_allocator<std::pair<const K, V>>>;

    template <typename K, typename V, typename C = acul::less<K>> using multimap =
        std::multimap<K, V, C, oneapi::tbb::scalable_allocator<std::pair<const K, V>>>;

    template <typename K, typename V, typename C, typename Alloc>
    size_t memory_usage_of(memory_usage_tag, const std::map<K, V, C, Alloc> &value)
    {
        return detail::tree_memory_usage(value);
    }

    template <typename K, typename V, typename C, typename Alloc>
    size_t memory_usage_of(memory_usage_tag, const std::multimap<K, V, C, Alloc> &value)
    {
        return detail::tree_memory_usage(value);
    }

} // namespace acul

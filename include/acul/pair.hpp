#pragma once

#include "memory/alloc.hpp"

namespace acul
{
    template <typename F, typename S> struct pair
    {
        F first;
        S second;

        bool operator==(const pair<F, S> &other) const { return first == other.first && second == other.second; }

        bool operator>(const pair<F, S> &other) const
        {
            return first > other.first || (first == other.first && second > other.second);
        }
        bool operator!=(const pair<F, S> &other) const { return !(*this == other); }
    };

    namespace detail
    {
        template <typename Pair> size_t pair_memory_usage(const Pair &value)
        {
            return sizeof(value) + get_memory_usage(value.first, value.second) - sizeof(value.first) -
                   sizeof(value.second);
        }
    } // namespace detail

    template <typename F, typename S>
        requires(has_memory_usage<F> || has_memory_usage<S>)
    size_t memory_usage_of(memory_usage_tag, const pair<F, S> &value)
    {
        return detail::pair_memory_usage(value);
    }

    template <typename F, typename S>
        requires(has_memory_usage<F> || has_memory_usage<S>)
    size_t memory_usage_of(memory_usage_tag, const std::pair<F, S> &value)
    {
        return detail::pair_memory_usage(value);
    }

} // namespace acul

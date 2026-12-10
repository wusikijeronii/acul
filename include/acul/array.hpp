#pragma once

#include "memory/alloc.hpp"
#include <array>

namespace acul
{
    using std::array;

    template <typename T, size_t N>
    size_t memory_usage_of(memory_usage_tag, const array<T, N> &values)
    {
        size_t bytes = sizeof(values);
        if constexpr (has_memory_usage<T>)
            for (const auto &value : values) bytes += get_memory_usage(value) - sizeof(T);
        return bytes;
    }

}
#pragma once

#include <optional>
#include "memory/alloc.hpp"

namespace acul
{
    using std::nullopt;
    using std::optional;

    template <typename T>
    size_t memory_usage_of(memory_usage_tag, const optional<T> &value)
    {
        return sizeof(value) + (value ? get_memory_usage(*value) - sizeof(T) : 0);
    }
} // namespace acul
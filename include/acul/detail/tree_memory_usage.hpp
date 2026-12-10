#pragma once

#include "../memory/alloc.hpp"

namespace acul::detail
{
    template <typename Tree> size_t tree_memory_usage(const Tree &values)
    {
        // Approximate standard-library tree nodes using three links and a color field.
        using Value = typename Tree::value_type;
        constexpr size_t alignment = alignof(Value) > alignof(void *) ? alignof(Value) : alignof(void *);
        constexpr size_t metadata = 3 * sizeof(void *) + sizeof(bool);
        const size_t node = align_up(align_up(metadata, alignof(Value)) + sizeof(Value), alignment);
        size_t bytes = sizeof(values) + values.size() * node;
        if constexpr (has_memory_usage<Value>)
            for (const auto &value : values) bytes += get_memory_usage(value) - sizeof(Value);
        return bytes;
    }
} // namespace acul::detail
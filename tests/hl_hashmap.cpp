#include <acul/hash/hl_hashmap.hpp>
#include <acul/vector.hpp>
#include "hashmap_common.hpp"

void test_hl_hashmap()
{
    using container_t = acul::hl_hashmap<int, int>;
    test_hashmap_basic<container_t>();
    test_hashmap_many_inserts_and_reads<container_t>();
    test_hashmap_iteration<container_t>();
    test_hashmap_update_path<container_t>();
    test_hashmap_erase<container_t>();

    acul::hl_hashmap<int, acul::vector<int>> nested(8);
    const size_t reserved = acul::get_memory_usage(nested);
    auto entry = nested.emplace(1, acul::vector<int>{}).first;
    entry->second.reserve(64);
    ACUL_ASSERT(acul::get_memory_usage(nested) == reserved + entry->second.capacity() * sizeof(int));
}

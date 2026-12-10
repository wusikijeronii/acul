#include <acul/assert.hpp>
#include <acul/cstring.hpp>
#include <acul/hash/utils.hpp>
#include <acul/scalars.hpp>
#include <acul/string/string.hpp>

void test_id_gen()
{
    acul::id_gen gen;

    u64 id1 = gen();
    u64 id2 = gen();
    u64 id3 = gen();

    ACUL_ASSERT(id1 != id2 || id2 != id3 || id1 != id3);
}

void test_crc32()
{
    const char *data = "The quick brown fox jumps over the lazy dog";
    u32 crc = acul::crc32(0, data, strlen(data));
    ACUL_ASSERT(crc != 0);
}

void test_hash_combine()
{
    size_t seed = 0;
    acul::string s = "example";
    acul::hash_combine(seed, s);
    ACUL_ASSERT(seed != 0);

    size_t seed2 = seed;
    acul::hash_combine(seed2, 42);
    ACUL_ASSERT(seed != seed2);
}

void test_hash_utils()
{
    test_id_gen();
    test_crc32();
    test_hash_combine();
}

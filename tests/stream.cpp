#include <acul/assert.hpp>
#include <acul/bin_stream.hpp>
#include <acul/list.hpp>
#include <acul/math/common.hpp>
#include <acul/string/string.hpp>
#include <acul/utility.hpp>

void test_bin_stream_basic_types()
{
    acul::bin_stream s;
    ACUL_ASSERT(!s.data());
    int a = 42;
    float b = 3.14f;
    s.write(a).write(b);

    int a2 = 0;
    float b2 = 0;
    s.read(a2).read(b2);

    ACUL_ASSERT(a2 == 42);
    ACUL_ASSERT(acul::math::abs(b2 - 3.14f) < 0.0001f);
}

void test_bin_stream_string()
{
    acul::string msg = "hello";
    acul::bin_stream s;
    s.write(msg);

    acul::string out;
    s.read(out);
    ACUL_ASSERT(out == "hello");
}

void test_bin_stream_list()
{
    acul::list<int> l = {1, 2, 3, 4};
    acul::bin_stream s;
    s.write(l);

    acul::list<int> l2;
    s.read(l2);
    ACUL_ASSERT(l2.size() == 4);
    int expected = 1;
    for (int v : l2) ACUL_ASSERT(v == expected++);
}

void test_bin_stream_vector()
{
    {
        const acul::vector<u8> values = {1u, 2u, 3u, 4u};
        acul::bin_stream stream;
        stream.write(values);

        acul::vector<u8> output;
        stream.read(output);
        ACUL_ASSERT(output.size() == values.size());
        for (size_t i = 0u; i < values.size(); ++i) ACUL_ASSERT(output[i] == values[i]);
    }
    {
        const acul::vector<u32> values = {10u, 20u, 30u};
        acul::bin_stream stream;
        stream.write(values);

        acul::vector<u32> output;
        stream.read(output);
        ACUL_ASSERT(output.size() == values.size());
        ACUL_ASSERT(output[0] == 10u && output[1] == 20u && output[2] == 30u);
    }
    {
        acul::bin_stream stream;
        stream.write(static_cast<acul::bin_stream::ss_type>(2u)).write(static_cast<u32>(10u));

        acul::vector<u32> output;
        bool caught = false;
        try
        {
            stream.read(output);
        }
        catch (const acul::runtime_error &)
        {
            caught = true;
        }
        ACUL_ASSERT(caught);
    }
}

void test_bin_stream_raw_data()
{
    char raw[] = "bin_test";
    acul::bin_stream s;
    s.write(raw, sizeof(raw));

    char out[sizeof(raw)] = {};
    s.read(out, sizeof(out));
    ACUL_ASSERT(memcmp(raw, out, sizeof(raw)) == 0);
}

void test_bin_stream_positioning()
{
    acul::bin_stream s;
    s.write(1).write(2).write(3);

    int val = 0;
    acul::vector<char> b;
    b.insert(b.end(), s.data(), s.data() + s.size());
    acul::bin_stream r{acul::move(b)};
    r.read(val);
    ACUL_ASSERT(val == 1);

    r.read(val);
    ACUL_ASSERT(val == 2);
}

void test_bin_stream_temporary_size()
{
    acul::bin_stream stream;
    stream.write(1).write(2);
    const auto full_size = stream.size();

    stream.size(sizeof(int));
    int value = 0;
    stream.read(value);
    ACUL_ASSERT(value == 1);

    bool caught = false;
    try
    {
        stream.read(value);
    }
    catch (const acul::runtime_error &)
    {
        caught = true;
    }
    ACUL_ASSERT(caught);

    stream.size(full_size);
    stream.read(value);
    ACUL_ASSERT(value == 2);
}

void test_bin_stream_exceptions()
{
    acul::bin_stream s;

    bool caught = false;
    try
    {
        s.pos(10);
    }
    catch (const acul::out_of_range &e)
    {
        caught = true;
    }
    ACUL_ASSERT(caught);

    caught = false;
    try
    {
        char *ptr = nullptr;
        s.read(ptr, 1);
    }
    catch (const acul::runtime_error &e)
    {
        caught = true;
    }
    ACUL_ASSERT(caught);
}

void test_stream()
{
    test_bin_stream_basic_types();
    test_bin_stream_string();
    test_bin_stream_list();
    test_bin_stream_vector();
    test_bin_stream_raw_data();
    test_bin_stream_positioning();
    test_bin_stream_temporary_size();
    test_bin_stream_exceptions();
}

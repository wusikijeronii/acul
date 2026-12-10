#include <acul/assert.hpp>
#include <acul/point.hpp>


void test_point()
{
    using acul::ipoint;
    const ipoint a{12, -6};
    const ipoint b{4, 2};
    static_assert(acul::is_same_v<decltype(a + b), ipoint>);
    static_assert(acul::is_same_v<decltype(a - b), ipoint>);
    static_assert(acul::is_same_v<decltype(-a), ipoint>);
    static_assert(acul::is_same_v<decltype(a * 2), ipoint>);
    static_assert(acul::is_same_v<decltype(a / 2), ipoint>);
    ACUL_ASSERT((a + b == ipoint{16, -4}));
    ACUL_ASSERT((a - b == ipoint{8, -8}));
    ACUL_ASSERT((-a == ipoint{-12, 6}));
    ACUL_ASSERT((a * 2 == ipoint{24, -12}));
    ACUL_ASSERT((a / 2 == ipoint{6, -3}));
    ACUL_ASSERT((a == ipoint{12, -6}));

    ipoint value = a;
    ACUL_ASSERT(&(value += b) == &value);
    ACUL_ASSERT((value == ipoint{16, -4}));
    ACUL_ASSERT(&(value -= b) == &value);
    ACUL_ASSERT(value == a);

    const acul::fpoint32 dpi{144.f, 192.f};
    ACUL_ASSERT((dpi / 96 == acul::fpoint32{1.5f, 2.f}));
}

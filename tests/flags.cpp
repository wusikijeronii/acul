#include <acul/assert.hpp>
#include <acul/enum.hpp>
#include <acul/scalars.hpp>

struct flag_bits
{
    enum enum_type : u32
    {
        a = 1 << 0,
        b = 1 << 1,
        c = 1 << 2,
    };
    using flag_bitmask = acul::true_type;
};

using flags = acul::flags<flag_bits>;

namespace flags_test
{
    struct global_flags_scope
    {
        enum enum_type : u32
        {
            enabled = 1
        };
    };
    ACUL_ENUM_FLAGS(global_flags);

    struct view
    {
        struct option_flags_scope
        {
            enum enum_type : u32
            {
                lines = 1,
                xray = 2,
                both = lines | xray
            };
        };
        ACUL_DECLARE_ENUM_FLAGS(option_flags);
        option_flags options;
    };

    ACUL_REGISTER_ENUM_FLAGS(view::option_flags);
} // namespace flags_test

namespace
{
    using nested_flags = flags_test::view::option_flags;
    static_assert(acul::is_same_v<decltype(nested_flags::lines | nested_flags::xray), nested_flags>);
    constexpr nested_flags xray = nested_flags::xray;
    static_assert(acul::is_same_v<decltype(xray & nested_flags::both), nested_flags>);
    static_assert((xray & nested_flags::both) == 2u && (nested_flags::both & xray) == 2u);
    static_assert(xray.has(nested_flags::both) && !xray.has(nested_flags::lines));
    static_assert(xray.has(2u) && !xray.has(0u));
    static_assert(acul::is_same_v<decltype(~flags_test::global_flags::enabled), flags_test::global_flags>);
    static_assert(acul::flag_traits<nested_flags>::all_flags == ~u32{0});
    static_assert([] {
        flags_test::view view{nested_flags::lines};
        view.options |= nested_flags::xray;
        view.options &= ~nested_flags::lines;
        view.options ^= nested_flags::xray;
        return view.options == 0;
    }());
} // namespace

void test_flags()
{
    // all flags
    auto all_flags = acul::compute_all_flags<flag_bits>();
    auto expected_mask = static_cast<flags::mask_t>(-1);
    ACUL_ASSERT(all_flags == expected_mask);

    // construct
    flags f0;
    ACUL_ASSERT(static_cast<flags::mask_t>(f0) == 0);

    flags f1(flag_bits::a);
    ACUL_ASSERT(static_cast<flags::mask_t>(f1) == static_cast<flags::mask_t>(flag_bits::a));

    flags f2(static_cast<flags::mask_t>(flag_bits::b));
    ACUL_ASSERT(static_cast<flags::mask_t>(f2) == static_cast<flags::mask_t>(flag_bits::b));

    // bit op
    flags combined = f1 | f2;
    ACUL_ASSERT(static_cast<flags::mask_t>(combined) ==
                (static_cast<flags::mask_t>(flag_bits::a) | static_cast<flags::mask_t>(flag_bits::b)));

    flags masked = combined & f1;
    ACUL_ASSERT(static_cast<flags::mask_t>(masked) == static_cast<flags::mask_t>(flag_bits::a));

    flags flipped = ~combined;
    ACUL_ASSERT((static_cast<flags::mask_t>(flipped) & static_cast<flags::mask_t>(flag_bits::a)) == 0);
    ACUL_ASSERT((static_cast<flags::mask_t>(flipped) & static_cast<flags::mask_t>(flag_bits::c)) != 0);

    // assign
    flags assign = f1;
    assign |= f2;
    ACUL_ASSERT(static_cast<flags::mask_t>(assign) == static_cast<flags::mask_t>(combined));

    assign &= f1;
    ACUL_ASSERT(static_cast<flags::mask_t>(assign) == static_cast<flags::mask_t>(f1));

    assign ^= f2;
    ACUL_ASSERT(static_cast<flags::mask_t>(assign) ==
                (static_cast<flags::mask_t>(f1) ^ static_cast<flags::mask_t>(f2)));

    // global operators
    auto and_result = (flag_bits::a & flag_bits::b);
    ACUL_ASSERT(static_cast<flags::mask_t>(and_result) == 0);

    auto or_result = (flag_bits::a | flag_bits::c);
    ACUL_ASSERT(static_cast<flags::mask_t>(or_result) ==
                (static_cast<flags::mask_t>(flag_bits::a) | static_cast<flags::mask_t>(flag_bits::c)));

    auto xor_result = (flag_bits::a ^ flag_bits::b);
    ACUL_ASSERT(static_cast<flags::mask_t>(xor_result) ==
                (static_cast<flags::mask_t>(flag_bits::a) ^ static_cast<flags::mask_t>(flag_bits::b)));

    auto not_result = ~(flag_bits::c);
    ACUL_ASSERT((static_cast<flags::mask_t>(not_result) & static_cast<flags::mask_t>(flag_bits::c)) == 0);

    // check
    flags fcheck(flag_bits::a);
    ACUL_ASSERT(fcheck & flag_bits::a);
    ACUL_ASSERT(!(fcheck & flag_bits::b));
}
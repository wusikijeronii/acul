#include <acul/assert.hpp>
#include <acul/enum.hpp>
#include <acul/scalars.hpp>

struct FlagBits
{
    enum enum_type : u32
    {
        A = 1 << 0,
        B = 1 << 1,
        C = 1 << 2,
    };
    using flag_bitmask = acul::true_type;
};

using Flags = acul::flags<FlagBits>;

namespace flags_test
{
    struct global_flags_scope
    {
        enum enum_type : u32 { enabled = 1 };
    };
    ACUL_ENUM_FLAGS(global_flags);

    struct view
    {
        struct option_flags_scope
        {
            enum enum_type : u32 { lines = 1, xray = 2 };
        };
        ACUL_DECLARE_ENUM_FLAGS(option_flags);
        option_flags options;
    };

    ACUL_REGISTER_ENUM_FLAGS(view::option_flags);
}

namespace
{
    using nested_flags = flags_test::view::option_flags;
    static_assert(acul::is_same_v<decltype(nested_flags::lines | nested_flags::xray), nested_flags>);
    static_assert(acul::is_same_v<decltype(nested_flags{} & nested_flags::lines), bool>);
    static_assert(acul::is_same_v<decltype(~flags_test::global_flags::enabled), flags_test::global_flags>);
    static_assert(acul::flag_traits<nested_flags>::all_flags == ~u32{0});
    static_assert([] {
        flags_test::view view{nested_flags::lines};
        view.options |= nested_flags::xray;
        view.options &= ~nested_flags::lines;
        view.options ^= nested_flags::xray;
        return view.options == 0;
    }());
}

void test_flags()
{
    // All flags
    auto all_flags = acul::compute_all_flags<FlagBits>();
    auto expected_mask = static_cast<Flags::mask_t>(-1);
    ACUL_ASSERT(all_flags == expected_mask);

    // Construct
    Flags f0;
    ACUL_ASSERT(static_cast<Flags::mask_t>(f0) == 0);

    Flags f1(FlagBits::A);
    ACUL_ASSERT(static_cast<Flags::mask_t>(f1) == static_cast<Flags::mask_t>(FlagBits::A));

    Flags f2(static_cast<Flags::mask_t>(FlagBits::B));
    ACUL_ASSERT(static_cast<Flags::mask_t>(f2) == static_cast<Flags::mask_t>(FlagBits::B));

    // Bit op
    Flags combined = f1 | f2;
    ACUL_ASSERT(static_cast<Flags::mask_t>(combined) ==
                (static_cast<Flags::mask_t>(FlagBits::A) | static_cast<Flags::mask_t>(FlagBits::B)));

    Flags masked = combined & f1;
    ACUL_ASSERT(static_cast<Flags::mask_t>(masked) == static_cast<Flags::mask_t>(FlagBits::A));

    Flags flipped = ~combined;
    ACUL_ASSERT((static_cast<Flags::mask_t>(flipped) & static_cast<Flags::mask_t>(FlagBits::A)) == 0);
    ACUL_ASSERT((static_cast<Flags::mask_t>(flipped) & static_cast<Flags::mask_t>(FlagBits::C)) != 0);

    // Assign
    Flags assign = f1;
    assign |= f2;
    ACUL_ASSERT(static_cast<Flags::mask_t>(assign) == static_cast<Flags::mask_t>(combined));

    assign &= f1;
    ACUL_ASSERT(static_cast<Flags::mask_t>(assign) == static_cast<Flags::mask_t>(f1));

    assign ^= f2;
    ACUL_ASSERT(static_cast<Flags::mask_t>(assign) ==
                (static_cast<Flags::mask_t>(f1) ^ static_cast<Flags::mask_t>(f2)));

    // Global operators
    auto and_result = (FlagBits::A & FlagBits::B);
    ACUL_ASSERT(static_cast<Flags::mask_t>(and_result) == 0);

    auto or_result = (FlagBits::A | FlagBits::C);
    ACUL_ASSERT(static_cast<Flags::mask_t>(or_result) ==
                (static_cast<Flags::mask_t>(FlagBits::A) | static_cast<Flags::mask_t>(FlagBits::C)));

    auto xor_result = (FlagBits::A ^ FlagBits::B);
    ACUL_ASSERT(static_cast<Flags::mask_t>(xor_result) ==
                (static_cast<Flags::mask_t>(FlagBits::A) ^ static_cast<Flags::mask_t>(FlagBits::B)));

    auto not_result = ~(FlagBits::C);
    ACUL_ASSERT((static_cast<Flags::mask_t>(not_result) & static_cast<Flags::mask_t>(FlagBits::C)) == 0);

    // Check
    Flags fcheck(FlagBits::A);
    ACUL_ASSERT(fcheck & FlagBits::A);
    ACUL_ASSERT(!(fcheck & FlagBits::B));
}
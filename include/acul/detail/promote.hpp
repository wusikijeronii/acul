#pragma once

#include <acul/compile_attributes.h>
#include "../scalars.hpp"

namespace acul::detail
{
    f32 promote_impl(f32);
    f64 promote_impl(char);
    f64 promote_impl(int);
    f64 promote_impl(unsigned);
    f64 promote_impl(long);
    f64 promote_impl(unsigned long);
    f64 promote_impl(long long);
    f64 promote_impl(unsigned long long);
    f64 promote_impl(f64);
    long double promote_impl(long double);

    template <typename... Args> using promote_t ACUL_NODEBUG = decltype((detail::promote_impl(Args()) + ...));
} // namespace acul::detail
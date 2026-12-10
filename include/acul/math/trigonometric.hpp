#pragma once

#include "../detail/promote.hpp"
#include "../scalars.hpp"

namespace acul::math
{
    // cos

    inline f32 cos(f32 x) noexcept { return __builtin_cosf(x); }
    inline f64 cos(f64 x) noexcept { return __builtin_cos(x); }
    inline long double cos(long double x) noexcept { return __builtin_cosl(x); }
    template <typename T> inline f64 cos(T x) noexcept { return __builtin_cos((f64)x); }

    // sin

    inline f32 sin(f32 x) noexcept { return __builtin_sinf(x); }
    inline f64 sin(f64 x) noexcept { return __builtin_sin(x); }
    inline long double sin(long double x) noexcept { return __builtin_sinl(x); }
    template <typename T> inline f64 sin(T x) noexcept { return __builtin_sin((f64)x); }

    // tan

    inline f32 tan(f32 x) noexcept { return __builtin_tanf(x); }
    inline f64 tan(f64 x) noexcept { return __builtin_tan(x); }
    inline long double tan(long double x) noexcept { return __builtin_tanl(x); }
    template <typename T> inline f64 tan(T x) noexcept { return __builtin_tan((f64)x); }

    // acos

    inline f32 acos(f32 x) noexcept { return __builtin_acosf(x); }
    inline f64 acos(f64 x) noexcept { return __builtin_acos(x); }
    inline long double acos(long double x) noexcept { return __builtin_acosl(x); }
    template <typename T> inline f64 acos(T x) noexcept { return __builtin_acos((f64)x); }

    // asin

    inline f32 asin(f32 x) noexcept { return __builtin_asinf(x); }
    inline f64 asin(f64 x) noexcept { return __builtin_asin(x); }
    inline long double asin(long double x) noexcept { return __builtin_asinl(x); }
    template <typename T> inline f64 asin(T x) noexcept { return __builtin_asin((f64)x); }

    // atan

    inline f32 atan(f32 x) noexcept { return __builtin_atanf(x); }
    inline f64 atan(f64 x) noexcept { return __builtin_atan(x); }
    inline long double atan(long double x) noexcept { return __builtin_atanl(x); }
    template <typename T> inline f64 atan(T x) noexcept { return __builtin_atan((f64)x); }

    // atan2

    inline f32 atan2(f32 y, f32 x) noexcept { return __builtin_atan2f(y, x); }
    inline f64 atan2(f64 x, f64 y) noexcept { return __builtin_atan2(x, y); }
    inline long double atan2(long double y, long double x) noexcept { return __builtin_atan2l(y, x); }
    template <typename Y, typename X> inline detail::promote_t<Y, X> atan2(Y y, X x) noexcept
    {
        using result_type = detail::promote_t<Y, X>;
        return math::atan2((result_type)y, (result_type)x);
    }

    // cosh

    inline f32 cosh(f32 x) noexcept { return __builtin_coshf(x); }
    inline f64 cosh(f64 x) noexcept { return __builtin_cosh(x); }
    inline long double cosh(long double x) noexcept { return __builtin_coshl(x); }
    template <typename T> inline f64 cosh(T x) noexcept { return __builtin_cosh((f64)x); }

    // sinh

    inline f32 sinh(f32 x) noexcept { return __builtin_sinhf(x); }
    inline f64 sinh(f64 x) noexcept { return __builtin_sinh(x); }
    inline long double sinh(long double x) noexcept { return __builtin_sinhl(x); }
    template <typename T> inline f64 sinh(T x) noexcept { return __builtin_sinh((f64)x); }

    // tanh

    inline f32 tanh(f32 x) noexcept { return __builtin_tanhf(x); }
    inline f64 tanh(f64 x) noexcept { return __builtin_tanh(x); }
    inline long double tanh(long double x) noexcept { return __builtin_tanhl(x); }
    template <typename T> inline f64 tanh(T x) noexcept { return __builtin_tanh((f64)x); }

    // acosh

    inline f32 acosh(f32 x) noexcept { return __builtin_acoshf(x); }
    inline f64 acosh(f64 x) noexcept { return __builtin_acosh(x); }
    inline long double acosh(long double x) noexcept { return __builtin_acoshl(x); }
    template <typename T> inline f64 acosh(T x) noexcept { return __builtin_acosh((f64)x); }

    // asinh

    inline f32 asinh(f32 x) noexcept { return __builtin_asinhf(x); }
    inline f64 asinh(f64 x) noexcept { return __builtin_asinh(x); }
    inline long double asinh(long double x) noexcept { return __builtin_asinhl(x); }
    template <typename T> inline f64 asinh(T x) noexcept { return __builtin_asinh((f64)x); }

    // atanh

    inline f32 atanh(f32 x) noexcept { return __builtin_atanhf(x); }
    inline f64 atanh(f64 x) noexcept { return __builtin_atanh(x); }
    inline long double atanh(long double x) noexcept { return __builtin_atanhl(x); }
    template <typename T> inline f64 atanh(T x) noexcept { return __builtin_atanh((f64)x); }
} // namespace acul
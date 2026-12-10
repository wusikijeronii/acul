#pragma once

#include "../detail/promote.hpp"
#include "../scalars.hpp"

namespace acul::math
{
    // sqrt

    inline f32 sqrt(f32 x) noexcept { return __builtin_sqrtf(x); }
    inline f64 sqrt(f64 x) noexcept { return __builtin_sqrt(x); }
    inline long double sqrt(long double x) noexcept { return __builtin_sqrtl(x); }
    template <typename T> inline f64 sqrt(T x) noexcept { return __builtin_sqrt((f64)x); }

    // cbrt

    [[nodiscard]] inline f32 cbrt(f32 x) noexcept { return __builtin_cbrtf(x); }
    [[nodiscard]] inline f64 cbrt(f64 x) noexcept { return __builtin_cbrt(x); }
    [[nodiscard]] inline long double cbrt(long double x) noexcept { return __builtin_cbrtl(x); }
    template <typename T> [[nodiscard]] inline f64 cbrt(T x) noexcept { return __builtin_cbrt((f64)x); }

    // exp

    inline f32 exp(f32 x) noexcept { return __builtin_expf(x); }
    inline f64 exp(f64 x) noexcept { return __builtin_exp(x); }
    inline long double exp(long double x) noexcept { return __builtin_expl(x); }
    template <typename T> inline f64 exp(T x) noexcept { return __builtin_exp((f64)x); }

    // frexp

    inline f32 frexp(f32 x, int *e) noexcept { return __builtin_frexpf(x, e); }
    inline f64 frexp(f64 x, int *e) noexcept { return __builtin_frexp(x, e); }
    inline long double frexp(long double x, int *e) noexcept { return __builtin_frexpl(x, e); }
    template <typename T> inline f64 frexp(T x, int *e) noexcept { return __builtin_frexp((f64)x, e); }

    // ldexp

    inline f32 ldexp(f32 x, int e) noexcept { return __builtin_ldexpf(x, e); }
    inline f64 ldexp(f64 x, int e) noexcept { return __builtin_ldexp(x, e); }
    inline long double ldexp(long double x, int e) noexcept { return __builtin_ldexpl(x, e); }
    template <typename T> inline f64 ldexp(T x, int e) noexcept { return __builtin_ldexp((f64)x, e); }

    // exp2

    inline f32 exp2(f32 x) noexcept { return __builtin_exp2f(x); }
    inline f64 exp2(f64 x) noexcept { return __builtin_exp2(x); }
    inline long double exp2(long double x) noexcept { return __builtin_exp2l(x); }
    template <typename T> inline f64 exp2(T x) noexcept { return __builtin_exp2((f64)x); }

    // expm1

    inline f32 expm1(f32 x) noexcept { return __builtin_expm1f(x); }
    inline f64 expm1(f64 x) noexcept { return __builtin_expm1(x); }
    inline long double expm1(long double x) noexcept { return __builtin_expm1l(x); }
    template <typename T> inline f64 expm1(T x) noexcept { return __builtin_expm1((f64)x); }

    // log

    inline f32 log(f32 x) noexcept { return __builtin_logf(x); }
    inline f64 log(f64 x) noexcept { return __builtin_log(x); }
    inline long double log(long double x) noexcept { return __builtin_logl(x); }
    template <typename T> inline f64 log(T x) noexcept { return __builtin_log((f64)x); }

    // log10

    inline f32 log10(f32 x) noexcept { return __builtin_log10f(x); }
    inline f64 log10(f64 x) noexcept { return __builtin_log10(x); }
    inline long double log10(long double x) noexcept { return __builtin_log10l(x); }
    template <typename T> inline f64 log10(T x) noexcept { return __builtin_log10((f64)x); }

    // log1p

    inline f32 log1p(f32 x) noexcept { return __builtin_log1pf(x); }
    inline f64 log1p(f64 x) noexcept { return __builtin_log1p(x); }
    inline long double log1p(long double x) noexcept { return __builtin_log1pl(x); }
    template <typename T> inline f64 log1p(T x) noexcept { return __builtin_log1p((f64)x); }

    // log2

    inline f32 log2(f32 x) noexcept { return __builtin_log2f(x); }
    inline f64 log2(f64 x) noexcept { return __builtin_log2(x); }
    inline long double log2(long double x) noexcept { return __builtin_log2l(x); }
    template <typename T> inline f64 log2(T x) noexcept { return __builtin_log2((f64)x); }

    // pow

    inline f32 pow(f32 x, f32 y) noexcept { return __builtin_powf(x, y); }
    inline f64 pow(f64 x, f64 y) noexcept { return __builtin_pow(x, y); }
    inline long double pow(long double x, long double y) noexcept { return __builtin_powl(x, y); }

    template <typename X, typename Y> inline detail::promote_t<X, Y> pow(X x, Y y) noexcept
    {
        using result_type = detail::promote_t<X, Y>;
        return math::pow((result_type)x, (result_type)y);
    }
} // namespace acul::math
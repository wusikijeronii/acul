#pragma once

#include "../detail/promote.hpp"
#include "../scalars.hpp"

namespace acul::math
{
    // abs

    [[nodiscard]] inline f32 abs(f32 x) noexcept { return __builtin_fabsf(x); }
    [[nodiscard]] inline f64 abs(f64 x) noexcept { return __builtin_fabs(x); }
    [[nodiscard]] inline long double abs(long double x) noexcept { return __builtin_fabsl(x); }
    [[nodiscard]] inline long abs(long x) noexcept { return __builtin_labs(x); }
    [[nodiscard]] inline long long abs(long long x) noexcept { return __builtin_llabs(x); }
    [[nodiscard]] inline int abs(int x) noexcept { return __builtin_abs(x); }

    // fma

    inline f32 fma(f32 x, f32 y, f32 z) noexcept { return __builtin_fmaf(x, y, z); }
    inline f64 fma(f64 x, f64 y, f64 z) noexcept { return __builtin_fma(x, y, z); }
    inline long double fma(long double x, long double y, long double z) noexcept { return __builtin_fmal(x, y, z); }

    template <typename X, typename Y, typename Z> inline detail::promote_t<X, Y, Z> fma(X x, Y y, Z z) noexcept
    {
        using result_type = detail::promote_t<X, Y, Z>;
        return math::fma((result_type)x, (result_type)y, (result_type)z);
    }

    // hypot

    inline f32 hypot(f32 x, f32 y) noexcept { return __builtin_hypotf(x, y); }
    inline long double hypot(long double x, long double y) noexcept { return __builtin_hypotl(x, y); }
    template <typename T> f64 hypot(T x, T y) noexcept { return __builtin_hypot((f64)x, (f64)y); }

    // fmod

    inline f32 fmod(f32 x, f32 y) noexcept { return __builtin_fmodf(x, y); }
    inline f64 fmod(f64 x, f64 y) noexcept { return __builtin_fmod(x, y); }
    inline long double fmod(long double x, long double y) noexcept { return __builtin_fmodl(x, y); }

    template <class X, class Y> inline detail::promote_t<X, Y> fmod(X x, Y y) noexcept
    {
        using result_type = detail::promote_t<X, Y>;
        return math::fmod((result_type)x, (result_type)y);
    }

    // modf

    inline f32 modf(f32 x, f32 *y) noexcept { return __builtin_modff(x, y); }
    inline f64 modf(f64 x, f64 *y) noexcept { return __builtin_modf(x, y); }
    inline long double modf(long double x, long double *y) noexcept { return __builtin_modfl(x, y); }

    // remainder

    inline f32 remainder(f32 x, f32 y) noexcept { return __builtin_remainderf(x, y); }
    inline long double remainder(long double x, long double y) noexcept { return __builtin_remainderl(x, y); }
    template <typename T> f64 remainder(T x, T y) noexcept { return __builtin_remainder((f64)x, (f64)y); }

    // ceil

    [[nodiscard]] inline f32 ceil(f32 x) noexcept { return __builtin_ceilf(x); }
    [[nodiscard]] inline f64 ceil(f64 x) noexcept { return __builtin_ceil(x); }
    [[nodiscard]] inline long double ceil(long double x) noexcept { return __builtin_ceill(x); }
    template <typename T> [[nodiscard]] inline f64 ceil(T x) noexcept { return __builtin_ceil((f64)x); }

    // floor

    [[nodiscard]] inline f32 floor(f32 x) noexcept { return __builtin_floorf(x); }
    [[nodiscard]] inline f64 floor(f64 x) noexcept { return __builtin_floor(x); }
    [[nodiscard]] inline long double floor(long double x) noexcept { return __builtin_floorl(x); }
    template <typename T> [[nodiscard]] inline f64 floor(T x) noexcept { return __builtin_floor((f64)x); }

    // round

    [[nodiscard]] inline f32 round(f32 x) noexcept { return __builtin_round(x); }
    [[nodiscard]] inline f64 round(f64 x) noexcept { return __builtin_round(x); }
    [[nodiscard]] inline long double round(long double x) noexcept { return __builtin_roundl(x); }
    template <typename T> [[nodiscard]] inline f64 round(T x) noexcept { return __builtin_round((f64)x); }

    // lround

    inline long lround(f32 x) noexcept { return __builtin_lroundf(x); }
    inline long lround(f64 x) noexcept { return __builtin_lround(x); }
    inline long lround(long double x) noexcept { return __builtin_lroundl(x); }
    template <typename T> inline long lround(T x) noexcept { return __builtin_lround((f64)x); }

    // llround

    inline long long llround(f32 x) noexcept { return __builtin_llroundf(x); }
    inline long long llround(long double x) noexcept { return __builtin_llroundl(x); }
    template <typename T> inline long long llround(T x) noexcept { return __builtin_llround((f64)x); }

    // trunc

    [[nodiscard]] inline f32 trunc(f32 x) noexcept { return __builtin_trunc(x); }
    [[nodiscard]] inline f64 trunc(f64 x) noexcept { return __builtin_trunc(x); }
    [[nodiscard]] inline long double trunc(long double x) noexcept { return __builtin_truncl(x); }
    template <typename T> [[nodiscard]] inline f64 trunc(T x) noexcept { return __builtin_trunc((f64)x); }

    // signbit

    [[nodiscard]] inline constexpr bool signbit(f32 x) noexcept { return __builtin_signbit(x); }
    [[nodiscard]] inline constexpr bool signbit(f64 x) noexcept { return __builtin_signbit(x); }
    [[nodiscard]] inline constexpr bool signbit(long double x) noexcept { return __builtin_signbit(x); }
    template <typename T> [[nodiscard]] inline constexpr bool signbit(T x) noexcept { return x < 0; }

    // isfinite

    template <typename T> [[nodiscard]] constexpr bool isfinite(T) noexcept { return true; }
    [[nodiscard]] inline constexpr bool isfinite(f32 x) noexcept { return __builtin_isfinite(x); }
    [[nodiscard]] inline constexpr bool isfinite(f64 x) noexcept { return __builtin_isfinite(x); }
    [[nodiscard]] inline constexpr bool isfinite(long double x) noexcept { return __builtin_isfinite(x); }

    // isinf

    template <typename T> [[nodiscard]] constexpr bool isinf(T) noexcept { return false; }
    [[nodiscard]] inline constexpr bool isinf(f32 x) noexcept { return __builtin_isinf(x); }
    [[nodiscard]] inline constexpr bool isinf(f64 x) noexcept { return __builtin_isinf(x); }
    [[nodiscard]] inline constexpr bool isinf(long double x) noexcept { return __builtin_isinf(x); }

    // isnan

    template <typename T> [[nodiscard]] constexpr bool isnan(T) noexcept { return false; }
    [[nodiscard]] inline constexpr bool isnan(f32 x) noexcept { return __builtin_isnan(x); }
    [[nodiscard]] inline constexpr bool isnan(f64 x) noexcept { return __builtin_isnan(x); }
    [[nodiscard]] inline constexpr bool isnan(long double x) noexcept { return __builtin_isnan(x); }
} // namespace acul::math
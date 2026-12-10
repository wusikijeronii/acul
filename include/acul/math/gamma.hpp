#pragma once

#include "../scalars.hpp"

namespace acul::math
{
    // lgamma

    inline f32 lgamma(f32 x) noexcept { return __builtin_lgammaf(x); }
    inline f64 lgamma(f64 x) noexcept { return __builtin_lgamma(x); }
    inline long double lgamma(long double x) noexcept { return __builtin_lgammal(x); }
    template <typename T> inline f64 lgamma(T x) noexcept { return __builtin_lgamma((f64)x); }

    // tgamma

    inline f32 tgamma(f32 x) noexcept { return __builtin_tgammaf(x); }
    inline f64 tgamma(f64 x) noexcept { return __builtin_tgamma(x); }
    inline long double tgamma(long double x) noexcept { return __builtin_tgammal(x); }
    template <typename T> inline f64 tgamma(T x) noexcept { return __builtin_tgamma((f64)x); }
} // namespace acul
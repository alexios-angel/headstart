#ifndef HEADSTART_DETAIL_GAMMA_FUNCTIONS_HPP
#define HEADSTART_DETAIL_GAMMA_FUNCTIONS_HPP

#include "power_functions.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// erf, erfc, tgamma and lgamma of <cmath>. Each returns the number that is
/// nearest to the exact result.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

inline constexpr uint64 inverse_root_pi_words[6] = {
    0x906eba8214db688d, 0x71d48a7f6bfec344, 0x1409a0ebac3e7517,
    0x39a15830cce620b0, 0xc0759cf859270f11, 0x40c036096cc79aeb,
};
inline constexpr uint64 half_ln_2_pi_words[6] = {
    0xeb3f8e4325f5a534, 0x94bc900144192023, 0xcfb08f8d13458b4d,
    0xdec6a3133daa155d, 0x212f9d7fe00e86bf, 0x93eabf905c5569bb,
};

/// erf(x) for 0 <= x <= 10: 2 / sqrt(pi) * e^(-x^2) times the sum of
/// x * (2 * x^2)^n / (1 * 3 * 5 * ... * (2 * n + 1)).
template <int Words>
constexpr wide_float<Words> sum_erf(const wide_float<Words> &x) noexcept {
  const wide_float<Words> square = x * x;
  wide_float<Words> term = x;
  wide_float<Words> sum = x;
  for (int n = 3; detail::matters(term, sum); n += 2) {
    term = term * (square * 2) / n;
    sum = sum + term;
  }
  return sum * detail::exponential(-square) *
         detail::normalize<Words>(inverse_root_pi_words, 1, false);
}

/// erfc(x) for x >= 5: 2 / sqrt(pi) * e^(-x^2) times a continued fraction,
/// 1 / (2 * x + 2 / (2 * x + 4 / (2 * x + 6 / ...))).
template <int Words>
constexpr wide_float<Words> divide_erfc(const wide_float<Words> &x) noexcept {
  wide_float<Words> top = x * 2;
  wide_float<Words> last_top = wide_one<Words>;
  wide_float<Words> bottom = wide_one<Words>;
  wide_float<Words> last_bottom;
  for (int n = 1; n <= 10 * Words * Words; ++n) {
    const wide_float<Words> next_top = top * x * 2 + last_top * (2 * n);
    const wide_float<Words> next_bottom =
        bottom * x * 2 + last_bottom * (2 * n);
    last_top = top;
    last_bottom = bottom;
    top = next_top;
    bottom = next_bottom;
  }
  return bottom / top * detail::exponential(-(x * x)) *
         detail::normalize<Words>(inverse_root_pi_words, 1, false);
}

template <class T> constexpr T find_erf(T x) noexcept {
  if (x == 0 || detail::is_nan(x)) {
    return x;
  }
  if (detail::absolute(x) > 10) {
    return x < 0 ? T(-1) : T(1);
  }
  auto result =
      detail::sum_erf(detail::widen<words_for<T>>(detail::absolute(x)));
  result.negative = x < 0;
  return detail::nearest<T>(result);
}
template <class T> constexpr T find_erfc(T x) noexcept {
  if (detail::is_nan(x)) {
    return x;
  }
  if (x < -10 || x > 120) {
    return x < 0 ? T(2) : T(0);
  }
  const auto size = detail::widen<words_for<T>>(detail::absolute(x));
  if (x >= 5) {
    return detail::nearest<T>(detail::divide_erfc(size));
  }
  const auto part = detail::sum_erf(size);
  return detail::nearest<T>(wide_one<words_for<T>> + (x < 0 ? part : -part));
}

/// B(2 * n) / (2 * n * (2 * n - 1)) for n = 1, 2, ..., where B are the numbers
/// of Bernoulli.
struct fraction {
  long long top;
  int bottom;
};
inline constexpr fraction stirling_factors[17] = {
    {1, 12},
    {-1, 360},
    {1, 1260},
    {-1, 1680},
    {1, 1188},
    {-691, 360360},
    {1, 156},
    {-3617, 122400},
    {43867, 244188},
    {-174611, 125400},
    {77683, 5796},
    {-236364091, 1506960},
    {657931, 300},
    // Without the LL it has no sign in the C++17 of Visual Studio.
    {-3392780147LL, 93960},
    {1723168255201, 2492028},
    {-7709321041217, 505920},
    {151628697551, 396},
};

/// Gamma(x) is e^logarithm / divisor.
template <int Words> struct gamma_parts {
  wide_float<Words> logarithm;
  wide_float<Words> divisor;
};

/// For x >= 1/2, with Stirling's series. It needs large numbers, and
/// Gamma(x) = Gamma(x + 1) / x makes one from any other.
template <int Words>
constexpr gamma_parts<Words> find_gamma(wide_float<Words> x) noexcept {
  constexpr auto one = wide_one<Words>;
  wide_float<Words> divisor = one;
  for (; x.exponent <= 6 + (Words / 3); x = x + one) {
    divisor = divisor * x;
  }
  const wide_float<Words> inverse = detail::inverse_root(x, 1);
  const wide_float<Words> square = inverse * inverse;
  wide_float<Words> sum;
  for (int i = 16; i >= 0; --i) {
    const long long top = stirling_factors[i].top;
    const auto size = static_cast<uint64>(top < 0 ? -top : top);
    sum = sum * square + detail::make_wide<Words>(0, size, 0, top < 0) /
                             stirling_factors[i].bottom;
  }
  const wide_float<Words> half = one / 2;
  const auto constant = detail::normalize<Words>(half_ln_2_pi_words, 0, false);
  return {
      (x - half) * detail::logarithm(x) - x + constant + sum * inverse,
      divisor,
  };
}

/// sin(pi * x). x - whole is only exact for the nearest whole number, so this
/// doesn't follow the direction of rounding that a program has set.
template <int Words, class T>
constexpr wide_float<Words> sine_of_pi_times(T x) noexcept {
  const T whole = detail::round_away(x);
  const auto result =
      detail::sine(detail::widen<Words>(x - whole) * half_pi<Words> * 2, false);
  return detail::is_odd(whole) ? -result : result;
}

/// Gamma(x) * Gamma(1 - x) = pi / sin(pi * x) turns every other number into one
/// from 1/2 on.
template <class T> constexpr T find_tgamma(T x) noexcept {
  constexpr int words = words_for<T>;
  if (x == 0) {
    return detail::with_sign_of(infinity<T>, x);
  }
  if (detail::is_nan(x) || (x < 0 && detail::cut_off(x) == x)) {
    return not_a_number<T>;
  }
  if (x > 2000) {
    return infinity<T>;
  }
  const auto wide = detail::widen<words>(x);
  if (x >= T(0.5)) {
    const auto parts = detail::find_gamma(wide);
    return detail::nearest<T>(detail::exponential(parts.logarithm) /
                              parts.divisor);
  }
  const auto sine = detail::sine_of_pi_times<words>(x);
  if (x < -2000) {
    return detail::overflow<T>(false, sine.negative);
  }
  const auto parts = detail::find_gamma(wide_one<words> - wide);
  return detail::nearest<T>(half_pi<words> * 2 * parts.divisor *
                            detail::exponential(-parts.logarithm) / sine);
}

/// ln(|Gamma(x)|)
template <class T> constexpr T find_lgamma(T x) noexcept {
  constexpr int words = words_for<T>;
  if (!detail::is_finite(x)) {
    return detail::absolute(x);
  }
  if (x <= 0 && detail::cut_off(x) == x) {
    return infinity<T>;
  }
  if (x == 1 || x == 2) {
    return 0;
  }
  const auto wide = detail::widen<words>(x);
  if (x >= T(0.5)) {
    const auto parts = detail::find_gamma(wide);
    return detail::nearest<T>(parts.logarithm -
                              detail::logarithm(parts.divisor));
  }
  auto sine = detail::sine_of_pi_times<words>(x);
  sine.negative = false;
  const auto parts = detail::find_gamma(wide_one<words> - wide);
  return detail::nearest<T>(
      detail::logarithm(half_pi<words> * 2 * parts.divisor / sine) -
      parts.logarithm);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

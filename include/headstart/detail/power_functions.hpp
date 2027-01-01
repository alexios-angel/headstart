#ifndef HEADSTART_DETAIL_POWER_FUNCTIONS_HPP
#define HEADSTART_DETAIL_POWER_FUNCTIONS_HPP

#include "../arch/arm64_math.hpp"
#include "../arch/x86_64_math.hpp"
#include "double_functions.hpp"
#include "whole_parts.hpp"
#include "wide_functions.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// exp, log, pow, roots and the hyperbolic functions of <cmath>. Each returns
/// the number that is nearest to the exact result.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

inline constexpr uint64 inverse_ln_2_words[6] = {
    0xb8aa3b295c17f0bb, 0xbe87fed0691d3e88, 0xeb577aa8dd695a58,
    0x8b25166cd1a13247, 0xde1c43f755176cd6, 0x24d92f75c16be0b3,
};
inline constexpr uint64 inverse_ln_10_words[6] = {
    0xde5bd8a937287195, 0x355baaafad33dc32, 0x3ee3460245c9a202,
    0x3a3f2d44f78ea53c, 0x75424efa1402f3f2, 0x92235592c6464a15,
};

/// A number that is too large for any type, or too small.
template <class T> constexpr T overflow(bool large, bool negative) noexcept {
  const T size = large ? infinity<T> : T(0);
  return negative ? -size : size;
}

template <class T> HEADSTART_COLD constexpr T find_exact_exp(T x) noexcept {
  if (!detail::is_finite(x)) {
    return detail::is_less(x, T(0)) ? T(0) : x;
  }
  const auto wide = detail::widen<words_for<T>>(x);
  if (wide.exponent > 14) {
    return detail::overflow<T>(x > 0, false);
  }
  return detail::nearest<T>(detail::exponential(wide));
}

template <class T> HEADSTART_COLD constexpr T find_whole_exp(T x) noexcept {
  if constexpr (mantissa_bits<T> <= 53) {
    T result{};
    if (detail::exp_quickly(x, result)) {
      return result;
    }
  }
  return detail::find_exact_exp(x);
}
template <class T> constexpr T find_exp(T x) noexcept {
  if constexpr (mantissa_bits<T> <= 53) {
    T result{};
    if (detail::has_plain_doubles() && detail::exp_in_doubles(x, result)) {
      return result;
    }
  }
  return detail::find_whole_exp(x);
}

template <class T> constexpr T find_exp2(T x) noexcept {
  constexpr int words = words_for<T>;
  if (!detail::is_finite(x)) {
    return detail::is_less(x, T(0)) ? T(0) : x;
  }
  if (detail::absolute(x) >= 32768) {
    return detail::overflow<T>(x > 0, false);
  }
  const T whole = detail::round_away(x);
  auto result = detail::exponential_less_one(detail::widen<words>(x - whole) *
                                             ln_2<words>) +
                wide_one<words>;
  result.exponent += static_cast<int>(whole);
  return detail::nearest<T>(result);
}

template <class T> constexpr T find_expm1(T x) noexcept {
  if (x == 0 || !detail::is_finite(x)) {
    return detail::is_less(x, T(0)) ? T(-1) : x;
  }
  const auto wide = detail::widen<words_for<T>>(x);
  if (wide.exponent > 14) {
    return x > 0 ? infinity<T> : T(-1);
  }
  return detail::nearest<T>(detail::exponential_less_one(wide));
}

/// The logarithm for a base, of which `factor` is 1 / ln(base).
template <class T, int Words>
constexpr T find_log(T x, const wide_float<Words> &factor) noexcept {
  if (x == 0) {
    return -infinity<T>;
  }
  if (detail::is_less(x, T(0))) {
    return not_a_number<T>;
  }
  if (!detail::is_finite(x)) {
    return x;
  }
  return detail::nearest<T>(detail::logarithm(detail::widen<Words>(x)) *
                            factor);
}
template <class T> HEADSTART_COLD constexpr T find_exact_log(T x) noexcept {
  return detail::find_log(x, wide_one<words_for<T>>);
}
template <class T> HEADSTART_COLD constexpr T find_whole_log(T x) noexcept {
  if constexpr (mantissa_bits<T> <= 53) {
    T result{};
    if (detail::log_quickly(x, result)) {
      return result;
    }
  }
  return detail::find_exact_log(x);
}
template <class T> constexpr T find_log(T x) noexcept {
  if constexpr (mantissa_bits<T> <= 53) {
    T result{};
    if (detail::has_plain_doubles() && detail::log_in_doubles(x, result)) {
      return result;
    }
  }
  return detail::find_whole_log(x);
}
template <class T> constexpr T find_log2(T x) noexcept {
  return detail::find_log(
      x, detail::normalize<words_for<T>>(inverse_ln_2_words, 1, false));
}
template <class T> constexpr T find_log10(T x) noexcept {
  return detail::find_log(
      x, detail::normalize<words_for<T>>(inverse_ln_10_words, -1, false));
}

template <class T> constexpr T find_log1p(T x) noexcept {
  if (detail::is_less(x, T(-1))) {
    return not_a_number<T>;
  }
  if (x == -1) {
    return -infinity<T>;
  }
  if (x == 0 || !detail::is_finite(x)) {
    return x;
  }
  return detail::nearest<T>(
      detail::logarithm_of_one_plus(detail::widen<words_for<T>>(x)));
}

/// x^y for finite numbers that aren't 0. Below 0 it is as above, with a minus.
template <class T>
HEADSTART_COLD constexpr T find_exact_pow(T x, T y, bool negative) noexcept {
  constexpr int words = words_for<T>;
  const auto exponent =
      detail::logarithm(detail::widen<words>(x)) * detail::widen<words>(y);
  if (exponent.exponent > 14) {
    return detail::overflow<T>(!exponent.negative, negative);
  }
  auto result = detail::without_noise(detail::exponential(exponent));
  result.negative = negative;
  return detail::nearest<T>(result);
}
template <class T>
constexpr T find_finite_pow(T x, T y, bool negative) noexcept {
  if constexpr (mantissa_bits<T> <= 53) {
    T result{};
    if (detail::pow_quickly(x, y, negative, result)) {
      return result;
    }
  }
  return detail::find_exact_pow(x, y, negative);
}
template <class T>
HEADSTART_COLD constexpr T find_whole_pow(T x, T y) noexcept {
  if (y == 0 || x == 1) {
    return 1;
  }
  if (detail::is_nan(x) || detail::is_nan(y)) {
    return detail::is_nan(x) ? x : y;
  }
  const T size = detail::absolute(x);
  const bool negative = detail::is_negative(x) && detail::is_odd(y);
  if (size == 0 || !detail::is_finite(x) ||
      (size != 1 && !detail::is_finite(y))) {
    return detail::overflow<T>((size > 1) == (y > 0), negative);
  }
  if (x < 0 && detail::cut_off(y) != y) {
    return not_a_number<T>;
  }
  if (size == 1) {
    return negative ? T(-1) : T(1);
  }
  return detail::find_finite_pow(size, y, negative);
}
template <bool Large, class T>
T find_pow_in_doubles(T x, T y, double y_half) noexcept {
  T result{};
  if (detail::pow_in_doubles<Large>(x, y, y_half, result)) {
    return result;
  }
  return detail::find_whole_pow(x, y);
}
/// This is so small that a compiler puts it where the call is. There y is
/// nearly always a constant, and what it says about y takes no time.
template <class T> constexpr T find_pow(T x, T y) noexcept {
  if constexpr (mantissa_bits<T> <= 53) {
    if (detail::has_plain_doubles()) {
      const double half = detail::upper_half(y);
      return detail::absolute(y) < 16
                 ? detail::find_pow_in_doubles<false>(x, y, half)
                 : detail::find_pow_in_doubles<true>(x, y, half);
    }
  }
  return detail::find_whole_pow(x, y);
}

/// sqrt(x), or 1 / x^(1/3) times x^(2/3).
template <class T> constexpr T find_sqrt(T x) noexcept {
  if (detail::is_less(x, T(0))) {
    return not_a_number<T>;
  }
#ifdef HEADSTART_ARCH_MATH
  if constexpr (mantissa_bits<T> == 24 || mantissa_bits<T> == 53) {
    if (!__builtin_is_constant_evaluated()) {
      return arch::square_root(processor_float<T>(x));
    }
  }
#endif
  if (x == 0 || !detail::is_finite(x)) {
    return x;
  }
  return detail::nearest<T>(
      detail::square_root(detail::widen<words_for<T>>(x)));
}
template <class T> constexpr T find_cbrt(T x) noexcept {
  if (x == 0 || !detail::is_finite(x)) {
    return x;
  }
  auto size = detail::widen<words_for<T>>(detail::absolute(x));
  const auto inverse = detail::inverse_root(size, 3);
  size = size * inverse * inverse;
  size.negative = x < 0;
  return detail::nearest<T>(size);
}

template <class T> constexpr T find_hypot(T x, T y, T z) noexcept {
  const T size[3] = {
      detail::absolute(x),
      detail::absolute(y),
      detail::absolute(z),
  };
  wide_float<words_for<T>> sum;
  bool is_known = true;
  for (const T one : size) {
    if (one == infinity<T>) {
      return one;
    }
    is_known = is_known && !detail::is_nan(one);
  }
  if (!is_known) {
    return not_a_number<T>;
  }
  for (const T one : size) {
    const auto wide = detail::widen<words_for<T>>(one);
    sum = sum + wide * wide;
  }
  return detail::nearest<T>(detail::without_noise(detail::square_root(sum)));
}
template <class T> constexpr T find_hypot(T x, T y) noexcept {
  return detail::find_hypot(x, y, T(0));
}

/// (e^x - e^-x) / 2, from e^x - 1, which is exact for small numbers, too.
template <class T> constexpr T find_sinh(T x) noexcept {
  if (x == 0 || !detail::is_finite(x)) {
    return x;
  }
  const auto size = detail::widen<words_for<T>>(detail::absolute(x));
  if (size.exponent > 14) {
    return detail::overflow<T>(true, x < 0);
  }
  const auto power = detail::exponential_less_one(size);
  auto result = (power + power / (power + wide_one<words_for<T>>)) / 2;
  result.negative = x < 0;
  return detail::nearest<T>(result);
}
template <class T> constexpr T find_cosh(T x) noexcept {
  if (!detail::is_finite(x)) {
    return detail::absolute(x);
  }
  const auto size = detail::widen<words_for<T>>(detail::absolute(x));
  if (size.exponent > 14) {
    return infinity<T>;
  }
  const auto power = detail::exponential(size);
  return detail::nearest<T>((power + detail::inverse_root(power, 1)) / 2);
}
template <class T> constexpr T find_tanh(T x) noexcept {
  if (x == 0 || detail::is_nan(x)) {
    return x;
  }
  if (detail::absolute(x) > 1000) {
    return x < 0 ? T(-1) : T(1);
  }
  constexpr int words = words_for<T>;
  const auto power = detail::exponential_less_one(
      detail::widen<words>(detail::absolute(x)) * 2);
  auto result = power / (power + detail::make_wide<words>(2));
  result.negative = x < 0;
  return detail::nearest<T>(result);
}

/// ln(x + sqrt(x^2 + 1)), written so that small numbers stay exact.
template <class T> constexpr T find_asinh(T x) noexcept {
  if (x == 0 || !detail::is_finite(x)) {
    return x;
  }
  constexpr auto one = wide_one<words_for<T>>;
  const auto size = detail::widen<words_for<T>>(detail::absolute(x));
  const auto square = size * size;
  const auto root = detail::square_root(square + one);
  auto result = detail::logarithm_of_one_plus(size + square / (root + one));
  result.negative = x < 0;
  return detail::nearest<T>(result);
}
template <class T> constexpr T find_acosh(T x) noexcept {
  if (detail::is_less(x, T(1))) {
    return not_a_number<T>;
  }
  if (x == 1 || !detail::is_finite(x)) {
    return x == 1 ? T(0) : x;
  }
  constexpr int words = words_for<T>;
  const auto more = detail::widen<words>(x) - wide_one<words>;
  const auto root =
      detail::square_root(more * (more + detail::make_wide<words>(2)));
  return detail::nearest<T>(detail::logarithm_of_one_plus(more + root));
}
template <class T> constexpr T find_atanh(T x) noexcept {
  const T size = detail::absolute(x);
  if (detail::is_less(T(1), size)) {
    return not_a_number<T>;
  }
  if (size == 1) {
    return detail::overflow<T>(true, x < 0);
  }
  if (x == 0 || detail::is_nan(x)) {
    return x;
  }
  const auto wide = detail::widen<words_for<T>>(size);
  auto result = detail::logarithm_of_one_plus(wide * 2 /
                                              (wide_one<words_for<T>> - wide)) /
                2;
  result.negative = x < 0;
  return detail::nearest<T>(result);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

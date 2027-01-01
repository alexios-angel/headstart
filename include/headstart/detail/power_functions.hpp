#ifndef HEADSTART_DETAIL_POWER_FUNCTIONS_HPP
#define HEADSTART_DETAIL_POWER_FUNCTIONS_HPP

#include "../arch/arm64_math.hpp"
#include "../arch/x86_64_math.hpp"
#include "nearest_number.hpp"
#include "whole_parts.hpp"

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

/// A formula that is e^x, or for a large x nearest to that.
struct same_exponent {
  template <class Number>
  constexpr Number exponent(const Number &x) const noexcept {
    return x;
  }
};
struct exp_formula : same_exponent {
  template <class Number>
  constexpr Number operator()(const Number &number) const noexcept {
    return detail::exponential(number);
  }
};
/// formula(x) for exp.
template <class Formula, class T>
HEADSTART_COLD constexpr T find_rare_power(Formula formula, T x) noexcept {
  if (detail::is_nan(x)) {
    return x;
  }
  return detail::is_finite(x) ? detail::find_power(formula, x)
                              : detail::overflow<T>(x > 0, false);
}
template <class T> constexpr T find_exp(T x) noexcept {
  T result{};
  return detail::has_first_way<T>() &&
                 detail::round_quickly(
                     detail::fast_exponential(detail::make_quick(x)), result)
             ? result
             : detail::find_rare_power(exp_formula(), x);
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

/// formula(x) for a logarithm that begins at `least`.
template <class Formula, class T>
HEADSTART_COLD constexpr T find_logarithm(Formula formula, T x,
                                          T least) noexcept {
  if (x == least) {
    return -infinity<T>;
  }
  if (detail::is_less(x, least)) {
    return not_a_number<T>;
  }
  if (x == least + 1) {
    return 0;
  }
  return detail::is_finite(x) ? detail::find_nearest(formula, x) : x;
}

struct log_formula {
  template <class Number>
  HEADSTART_ALWAYS_INLINE constexpr Number
  operator()(const Number &number) const noexcept {
    return detail::logarithm(number);
  }
};
template <class T> constexpr T find_log(T x) noexcept {
  T result{};
  return detail::has_first_way<T>() &&
                 detail::round_quickly(
                     detail::fast_logarithm<true>(detail::make_quick(x)),
                     result)
             ? result
             : detail::find_logarithm(log_formula(), x, T(0));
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

struct pow_formula {
  template <class Number>
  constexpr Number exponent(const Number &x, const Number &y) const noexcept {
    return detail::logarithm(x) * y;
  }
  template <class Number>
  constexpr Number operator()(const Number &x, const Number &y) const noexcept {
    return detail::without_noise(detail::exponential(exponent(x, y)));
  }
};
/// The product of the larger halves is exact. The rest of it is less than 1 /
/// 2^14, and off by 1 / 2^64 with what that changes in fast_raise(). For a y
/// from 16 on, the logarithm needs a new larger half first.
template <bool Large, class Double>
HEADSTART_ALWAYS_INLINE quick_number<Double> fast_pow(Double x,
                                                      Double y) noexcept {
  if (!detail::has_logarithm<true>(x)) {
    return hopeless<Double>;
  }
  auto log = detail::fast_logarithm<true>(detail::make_quick(x));
  if constexpr (Large) {
    log = detail::tidy(log);
  }
  const Double part = detail::upper_half(log.high);
  const Double half = detail::upper_half(y);
  return detail::fast_exponential<Double>({
      part * half,
      (part * (y - half)) + (((log.high - part) + log.low) * y),
      (detail::absolute(y) * log.error) + 0x1p-64,
  });
}
template <class T> HEADSTART_COLD constexpr T find_rare_pow(T x, T y) noexcept {
  if (y == 0 || x == 1) {
    return 1;
  }
  if (detail::is_nan(x) || detail::is_nan(y)) {
    return detail::is_nan(x) ? x : y;
  }
  const T size = detail::absolute(x);
  const bool negative = detail::is_negative(x) && detail::is_odd(y);
  // With such a y the power of any number but 1 is too large or too small.
  if (size == 0 || !detail::is_finite(x) ||
      (size != 1 && !(detail::absolute(y) < T(0x1p+127)))) {
    return detail::overflow<T>((size > 1) == (y > 0), negative);
  }
  if (x < 0 && detail::cut_off(y) != y) {
    return not_a_number<T>;
  }
  const T result =
      size == 1 ? T(1) : detail::find_power(pow_formula(), size, y);
  return negative ? -result : result;
}
template <class T> constexpr T find_pow(T x, T y) noexcept {
  if (detail::has_first_way<T>()) {
    T result{};
    const auto a = detail::as_double(x);
    const auto b = detail::as_double(y);
    if (detail::round_quickly(detail::absolute(b) < 16
                                  ? detail::fast_pow<false>(a, b)
                                  : detail::fast_pow<true>(a, b),
                              result)) {
      return result;
    }
  }
  return detail::find_rare_pow(x, y);
}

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
struct cbrt_formula {
  template <class Number>
  HEADSTART_ALWAYS_INLINE constexpr Number
  operator()(const Number &size) const noexcept {
    return detail::cube_root(size);
  }
};
template <class T> constexpr T find_cbrt(T x) noexcept {
  const T size = detail::absolute(x);
  T result{};
  if (!detail::has_first_way<T>() ||
      !detail::round_quickly(cbrt_formula()(detail::make_quick(size)),
                             result)) {
    if (x == 0 || !detail::is_finite(x)) {
      return x;
    }
    result = detail::find_nearest(cbrt_formula(), size);
  }
  return detail::with_sign_of(result, x);
}

/// sqrt(x^2 + high + low) for an exact x, from a double that is next to it. A
/// processor finds that one while it calculates the exact sum. The square of
/// the larger half of x is exact. The rest is less than 1 / 2^24 of the sum,
/// and rounded twice.
template <class Double>
HEADSTART_ALWAYS_INLINE quick_number<Double>
root_of_sum(Double x, Double high, Double low, Double root) noexcept {
  const Double part = detail::upper_half(x);
  const auto sum = detail::add_exactly(part * part, high);
  return detail::mend_root<Double>(
      {
          sum.high,
          sum.low + (((x - part) * (x + part)) + low),
          -0.0,
      },
      root);
}
template <class Double>
HEADSTART_ALWAYS_INLINE quick_number<Double> fast_hypot(Double x,
                                                        Double y) noexcept {
  const Double part = detail::upper_half(y);
  const Double root = detail::rough_root((x * x) + (y * y));
  // Larger squares don't fit, and smaller ones aren't exact.
  return root > 0x1p-450 && root < 0x1p+500
             ? detail::root_of_sum(x, part * part, (y - part) * (y + part),
                                   root)
             : hopeless<Double>;
}
struct hypot_formula {
  template <class Number>
  constexpr Number operator()(const Number &x, const Number &y,
                              const Number &z) const noexcept {
    return detail::without_noise(
        detail::square_root((x * x) + (y * y) + (z * z)));
  }
};
template <class T>
HEADSTART_COLD constexpr T find_hypot(T x, T y, T z) noexcept {
  if (!detail::is_finite(x) || !detail::is_finite(y) || !detail::is_finite(z)) {
    const bool is_infinite = detail::absolute(x) == infinity<T> ||
                             detail::absolute(y) == infinity<T> ||
                             detail::absolute(z) == infinity<T>;
    return is_infinite ? infinity<T> : not_a_number<T>;
  }
  return detail::find_exactly(hypot_formula(), x, y, z);
}
template <class T> constexpr T find_hypot(T x, T y) noexcept {
  T result{};
  return detail::has_first_way<T>() &&
                 detail::round_quickly(detail::fast_hypot(detail::as_double(x),
                                                          detail::as_double(y)),
                                       result)
             ? result
             : detail::find_hypot(x, y, T(0));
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

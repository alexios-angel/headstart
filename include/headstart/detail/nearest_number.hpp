#ifndef HEADSTART_DETAIL_NEAREST_NUMBER_HPP
#define HEADSTART_DETAIL_NEAREST_NUMBER_HPP

#include "quarter_turns.hpp"
#include "quick_functions.hpp"
#include "whole_parts.hpp"
#include "wide_functions.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// How a function of <cmath> finds the number that is nearest to its exact
/// result. Its formula is written once, for two kinds of numbers:
///
/// - quick_number, with 65 right bits or more. For one of some thousand doubles
///   that isn't enough.
/// - wide_float, which is always enough and takes some microseconds.
///
/// At run time some functions ask a shorter formula first, of about 60 bits.
/// One of some hundred doubles needs the other two.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

// What a formula needs besides the functions of both kinds: whole numbers, and
// constants of the same kind as another number.
template <int Words>
constexpr wide_float<Words> operator+(const wide_float<Words> &a,
                                      int b) noexcept {
  return a + detail::make_wide<Words>(b);
}
template <int Words>
constexpr wide_float<Words> operator/(int a,
                                      const wide_float<Words> &b) noexcept {
  return detail::make_wide<Words>(a) / b;
}
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
operator+(const quick_number<Double> &a, int b) noexcept {
  return a + detail::make_quick(b);
}
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
operator/(int a, const quick_number<Double> &b) noexcept {
  return detail::make_quick(a) / b;
}

template <int Words>
constexpr wide_float<Words> halve(wide_float<Words> x) noexcept {
  --x.exponent;
  return x;
}
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
halve(const quick_number<Double> &x) noexcept {
  return {x.high * 0.5, x.low * 0.5, x.error * 0.5};
}

template <int Words>
constexpr wide_float<Words> constant_like(const wide_float<Words> &,
                                          const uint64 (&words)[6],
                                          int exponent) noexcept {
  return detail::normalize<Words>(words, exponent, false);
}
/// Its first 53 bits, and the next 63.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
constant_like(const quick_number<Double> &, const uint64 (&words)[6],
              int exponent) noexcept {
  const auto unit = detail::raw_bits<double>(
      static_cast<uint64>(1023 - 53 + exponent) << 52U);
  return {
      static_cast<double>(static_cast<long long>(words[0] >> 11U)) * unit,
      static_cast<double>(static_cast<long long>(
          ((words[0] << 53U) | (words[1] >> 11U)) >> 1U)) *
          (unit * 0x1p-63),
      unit * 0x1p-52,
  };
}

template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
without_noise(const quick_number<Double> &x) noexcept {
  return x;
}

template <int Words>
constexpr wide_float<Words> sine_of(const wide_float<Words> &x,
                                    int quarters) noexcept {
  const turned_angle<Words> angle = detail::take_quarters(x);
  quarters += angle.quarters;
  const auto result = detail::sine(angle.rest, quarters % 2 != 0);
  return quarters % 4 < 2 ? result : -result;
}
template <int Words>
constexpr wide_float<Words> cube_root(const wide_float<Words> &x) noexcept {
  const auto inverse = detail::inverse_root(x, 3);
  return x * inverse * inverse;
}

/// Whether the sizes of some numbers are less than a limit.
template <class... T> constexpr bool are_below(double limit, T... x) noexcept {
  return (detail::is_less(detail::absolute(static_cast<double>(x)), limit) &&
          ...);
}

/// Whether a function first tries a formula for doubles that is as short as
/// possible. In a constant that would only take longer.
template <class T> constexpr bool has_first_way() noexcept {
  return mantissa_bits<T> <= 53 && !__builtin_is_constant_evaluated() &&
         detail::has_plain_doubles();
}

/// Rounds f(x), if x is so small that there is a short series for it. Most
/// other ways know a small result less well than a large one.
template <class T>
HEADSTART_ALWAYS_INLINE constexpr bool round_small(small_function f, T x,
                                                   T &result) noexcept {
  if (!detail::has_first_way<T>() || !(detail::absolute(x) < T(0.125)) ||
      !detail::round_quickly(detail::find_small(f, detail::as_double(x)),
                             result)) {
    return false;
  }
  result = detail::with_sign_of(result, x);
  return true;
}

template <class Formula, class T, class... More>
HEADSTART_COLD constexpr T find_exactly(Formula formula, T x,
                                        More... more) noexcept {
  constexpr int words = words_for<T>;
  return detail::nearest<T>(
      formula(detail::widen<words>(x), detail::widen<words>(more)...));
}
/// How large a number can be that a formula takes in doubles. Most of them have
/// a square, and a constant must not have one that is too large for a double.
template <class Formula> inline constexpr double largest_for = 0x1p+500;
/// The T that is nearest to formula(x, more...). All of them are a T.
template <class Formula, class T, class... More>
HEADSTART_COLD constexpr T find_nearest(Formula formula, T x,
                                        More... more) noexcept {
  if constexpr (mantissa_bits<T> <= 53) {
    T result{};
    if (detail::has_plain_doubles() &&
        detail::are_below(largest_for<Formula>, x, more...) &&
        detail::round_quickly(
            formula(detail::make_quick(x), detail::make_quick(more)...),
            result)) {
      return result;
    }
  }
  return detail::find_exactly(formula, x, more...);
}
/// Rounds e^x to the nearest T, also if that is too large or too small for a
/// normal one.
template <class Double, class T>
constexpr bool round_power(const quick_number<Double> &x, T &result) noexcept {
  constexpr bool is_short = mantissa_bits<T> < 53;
  // e^-746 is less than half of the smallest double, and e^710 is too large.
  if (!(x.high > (is_short ? -104 : -746) && x.high < (is_short ? 89 : 710))) {
    result = x.high > 0 ? infinity<T> : T(0);
    return true;
  }
  // A power from 0.998 to 1.998, and the exponent that it lacks. That has 12
  // bits, and a sign.
  auto count = detail::count_powers(x);
  const int exponent =
      static_cast<int>(((count.steps >> 8U) + 2048U) & 4095U) - 2048;
  count.steps &= 255U;
  auto power = detail::raise(count);
  power.error += power.high * x.error;
  constexpr int most = (exponent_count<T> / 2) - 1;
  const bool is_normal = exponent <= most && (is_short || exponent > 1 - most);
  if (is_normal) {
    // A normal double keeps its bits. A float doesn't, so both numbers are
    // further away than the exact one, and it can be rounded twice.
    const auto scale =
        detail::raw_bits<double>(static_cast<uint64>(1023 + exponent) << 52U);
    power.error += is_short ? 0x1p-51 : 0;
    result = static_cast<T>(
        detail::finish(power.high + detail::finish(power.low + power.error)) *
        scale);
    return result ==
           static_cast<T>(
               detail::finish(power.high +
                              detail::finish(power.low - power.error)) *
               scale);
  }
  // A double with less bits can't be rounded twice, so these sums are exact.
  const auto high = detail::widen<short_words<T>>(power.high);
  auto more = high + detail::widen<short_words<T>>(power.low + power.error);
  auto less = high + detail::widen<short_words<T>>(power.low - power.error);
  more.exponent += exponent;
  less.exponent += exponent;
  result = detail::nearest<T>(more);
  return result == detail::nearest<T>(less);
}
/// The same for a formula that is nearest to e^formula.exponent(x, more...)
/// here. It can be too large or too small for a T.
template <class Formula, class T, class... More>
HEADSTART_COLD constexpr T find_power(Formula formula, T x,
                                      More... more) noexcept {
  if constexpr (mantissa_bits<T> <= 53) {
    T result{};
    if (detail::has_plain_doubles() &&
        detail::round_power(formula.exponent(detail::make_quick(x),
                                             detail::make_quick(more)...),
                            result)) {
      return result;
    }
  }
  return detail::find_exactly(formula, x, more...);
}
/// Whether x is so small that f(x) is nearest to f(0) + x, as x^3 / 6 or x^2
/// don't count any more. A long double has more digits.
template <class T> constexpr bool is_tiny(T x, double limit) noexcept {
  return mantissa_bits<T> <= 53 && detail::are_below(limit, x);
}
/// formula(x) where only the sign changes with that of x. Infinity gives
/// infinity.
template <class Formula, class T>
HEADSTART_COLD constexpr T find_rare_odd(Formula formula, T x) noexcept {
  if (x == 0 || !detail::is_finite(x) || detail::is_tiny(x, 0x1p-27)) {
    return x;
  }
  const T result = detail::find_nearest(formula, detail::absolute(x));
  return detail::is_negative(x) ? -result : result;
}
/// The same for a formula that is short enough to be the first way, too.
template <class Formula, class T>
constexpr T find_odd(Formula formula, T x) noexcept {
  T result{};
  return detail::has_first_way<T>() &&
                 detail::round_quickly(
                     formula(detail::make_quick(detail::absolute(x))), result)
             ? detail::with_sign_of(result, x)
             : detail::find_rare_odd(formula, x);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

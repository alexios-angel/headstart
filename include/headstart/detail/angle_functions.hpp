#ifndef HEADSTART_DETAIL_ANGLE_FUNCTIONS_HPP
#define HEADSTART_DETAIL_ANGLE_FUNCTIONS_HPP

#include "nearest_number.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// sin, cos, tan and their inverses in <cmath>. Each returns the number that is
/// nearest to the exact result.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The sine for 0 quarter turns more, and the cosine for 1.
template <int Quarters> struct sine_formula {
  template <class Number>
  HEADSTART_ALWAYS_INLINE constexpr auto
  operator()(const Number &size) const noexcept {
    return detail::sine_of(size, Quarters);
  }
  template <class Double>
  HEADSTART_ALWAYS_INLINE auto
  operator()(const counted_steps<Double> &x) const noexcept {
    return detail::sine_of<true>(x, Quarters);
  }
};
template <int Quarters>
inline constexpr double largest_for<sine_formula<Quarters>> =
    0x1.fffffffffffffp+1023;
struct tan_formula {
  template <class Number>
  HEADSTART_ALWAYS_INLINE constexpr auto
  operator()(const Number &size) const noexcept {
    return detail::sine_of(size, 0) / detail::sine_of(size, 1);
  }
};
template <>
inline constexpr double largest_for<tan_formula> = 0x1.fffffffffffffp+1023;
/// Tries one of them for a double below 1024, whose steps are easy to count. A
/// sine of 0 would lose its sign.
template <class Formula, class T>
HEADSTART_ALWAYS_INLINE constexpr bool turn_quickly(Formula formula, T x,
                                                    T &result) noexcept {
  const auto number = detail::as_double(x);
  return detail::has_first_way<T>() &&
         detail::raw_bits<uint64>(detail::absolute(number)) - 1 <
             (uint64{1033} << 52U) - 1 &&
         detail::round_quickly(formula(detail::count_few_steps(number)),
                               result);
}
template <class T> constexpr T find_sin(T x) noexcept {
  T result{};
  return detail::round_small(small_sin, x, result) ||
                 detail::turn_quickly(sine_formula<0>(), x, result)
             ? result
             : detail::find_rare_odd(sine_formula<0>(), detail::is_finite(x)
                                                            ? x
                                                            : not_a_number<T>);
}
template <class T> constexpr T find_cos(T x) noexcept {
  T result{};
  if (detail::turn_quickly(sine_formula<1>(), x, result)) {
    return result;
  }
  if (!detail::is_finite(x)) {
    return not_a_number<T>;
  }
  return detail::is_tiny(x, 0x1p-27)
             ? T(1)
             : detail::find_nearest(sine_formula<1>(), detail::absolute(x));
}
template <class T> constexpr T find_tan(T x) noexcept {
  T result{};
  return detail::round_small(small_tan, x, result) ||
                 detail::turn_quickly(tan_formula(), x, result)
             ? result
             : detail::find_rare_odd(
                   tan_formula(), detail::is_finite(x) ? x : not_a_number<T>);
}

/// Half a turn, as a number of the same kind.
template <class Number>
HEADSTART_ALWAYS_INLINE constexpr Number half_turn(const Number &x) noexcept {
  return detail::constant_like(x, half_pi_words, 2);
}

struct atan2_formula {
  bool is_below_0;
  template <class Number>
  constexpr Number operator()(const Number &up,
                              const Number &along) const noexcept {
    const Number result = detail::angle(up, along);
    return is_below_0 ? detail::half_turn(up) - result : result;
  }
};
template <class Double>
HEADSTART_ALWAYS_INLINE quick_number<Double>
fast_atan2(Double up, Double along, bool is_below_0) noexcept {
  // fast_angle() can only take a longer side from 1 / 2^900 to 2^900, and no
  // NaN, which isn't in its table.
  const Double both = up + along;
  if (!(both > 0x1p-900 && both < 0x1p+900)) {
    return hopeless<Double>;
  }
  const auto acute = detail::fast_angle<true, Double>(up, along, -0.0);
  const unsigned below = is_below_0 ? 1 : 0;
  return detail::add_quarters(acute.is_steep |
                                  (2 * below * (1 - acute.is_steep)),
                              acute.is_steep != below, acute.angle);
}
template <class T>
HEADSTART_COLD constexpr T find_rare_atan2(T y, T x) noexcept {
  if (detail::is_nan(x) || detail::is_nan(y)) {
    return not_a_number<T>;
  }
  T up = detail::absolute(y);
  T along = detail::absolute(x);
  if (y == 0) {
    along = 1;
  } else if (!detail::is_finite(x) || !detail::is_finite(y)) {
    // Only what is infinite counts, and both are equally large then.
    up = detail::is_finite(y) ? T(0) : T(1);
    along = detail::is_finite(x) ? T(0) : T(1);
  }
  if (up == 0 && !detail::is_negative(x)) {
    return detail::with_sign_of(T(0), y);
  }
  const T result =
      detail::find_nearest(atan2_formula{detail::is_negative(x)}, up, along);
  return detail::is_negative(y) ? -result : result;
}
/// The angle of the point (x, y) from the x axis, which goes around once.
template <class T> constexpr T find_atan2(T y, T x) noexcept {
  T result{};
  return detail::has_first_way<T>() &&
                 detail::round_quickly(
                     detail::fast_atan2(detail::as_double(detail::absolute(y)),
                                        detail::as_double(detail::absolute(x)),
                                        detail::is_negative(x)),
                     result)
             ? detail::with_sign_of(result, y)
             : detail::find_rare_atan2(y, x);
}
template <class T> constexpr T find_atan(T x) noexcept {
  T result{};
  return detail::round_small(small_atan, x, result)
             ? result
             : detail::find_atan2(x, T(1));
}

/// The angle beside one of the short sides of a right triangle, whose longest
/// side is 1.
struct side_formula {
  bool is_sine;
  bool is_below_0;
  template <class Number>
  constexpr Number operator()(const Number &size) const noexcept {
    const Number other = detail::square_root((-size + 1) * (size + 1));
    return atan2_formula{is_below_0}(is_sine ? size : other,
                                     is_sine ? other : size);
  }
};
/// Some quarter turns more or less than asin(x). 1 - x^2 is exact apart from 1
/// / 2^77, which is less than 1 / 2^66 of it for an x that isn't closer to 1
/// than 1 / 2^12.
template <class Double>
HEADSTART_ALWAYS_INLINE quick_number<Double>
fast_asin(Double x, unsigned quarters, bool is_less) noexcept {
  if (!(x < 0x1.ffep-1)) {
    return hopeless<Double>;
  }
  const Double part = detail::upper_half(x);
  const auto sum = detail::add_less<Double>(1, -(part * part));
  const auto other = detail::mend_root<Double>(
      {
          sum.high,
          sum.low - ((x - part) * (x + part)),
          -0.0,
      },
      detail::rough_root(1 - (x * x)));
  const auto acute = detail::fast_angle<false>(x, other.high, other.low);
  return detail::add_quarters(is_less ? quarters - acute.is_steep
                                      : quarters + acute.is_steep,
                              is_less != (acute.is_steep != 0), acute.angle);
}
template <class T> constexpr T find_asin(T x) noexcept {
  const T size = detail::absolute(x);
  T result{};
  if (detail::round_small(small_asin, x, result)) {
    return result;
  }
  if (detail::has_first_way<T>() &&
      detail::round_quickly(
          detail::fast_asin(detail::as_double(size), 0, false), result)) {
    return detail::with_sign_of(result, x);
  }
  if (detail::is_less(size, T(1))) {
    return detail::find_rare_odd(side_formula{true, false}, x);
  }
  return size == 1 ? detail::find_atan2(x, T(0)) : not_a_number<T>;
}
template <class T> constexpr T find_acos(T x) noexcept {
  const T size = detail::absolute(x);
  const bool is_below_0 = detail::is_less(x, T(0));
  T result{};
  if (detail::has_first_way<T>() &&
      detail::round_quickly(
          detail::fast_asin(detail::as_double(size), 1, !is_below_0), result)) {
    return result;
  }
  if (detail::is_less(size, T(1))) {
    return detail::find_nearest(side_formula{false, is_below_0}, size);
  }
  return size == 1 ? detail::find_atan2(T(0), x) : not_a_number<T>;
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

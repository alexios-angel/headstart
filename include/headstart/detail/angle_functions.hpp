#ifndef HEADSTART_DETAIL_ANGLE_FUNCTIONS_HPP
#define HEADSTART_DETAIL_ANGLE_FUNCTIONS_HPP

#include "double_functions.hpp"
#include "quarter_turns.hpp"
#include "whole_parts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// sin, cos, tan and their inverses in <cmath>. Each returns the number that is
/// nearest to the exact result.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The sine of an angle and some more quarter turns.
template <int Words>
constexpr wide_float<Words> turn_sine(const turned_angle<Words> &angle,
                                      int quarters) noexcept {
  quarters += angle.quarters;
  const auto result = detail::sine(angle.rest, quarters % 2 != 0);
  return quarters % 4 < 2 ? result : -result;
}

template <class T> HEADSTART_COLD constexpr T find_exact_sin(T x) noexcept {
  if (x == 0 || !detail::is_finite(x)) {
    return x == 0 ? x : not_a_number<T>;
  }
  const auto size = detail::widen<words_for<T>>(detail::absolute(x));
  const auto result = detail::turn_sine(detail::take_quarters(size), 0);
  return detail::nearest<T>(x < 0 ? -result : result);
}
template <class T> HEADSTART_COLD constexpr T find_whole_sin(T x) noexcept {
  if constexpr (mantissa_bits<T> <= 53) {
    T result{};
    if (detail::sin_quickly(x, 0, result)) {
      return result;
    }
  }
  return detail::find_exact_sin(x);
}
template <class T> constexpr T find_sin(T x) noexcept {
  if constexpr (mantissa_bits<T> <= 53) {
    T result{};
    if (detail::has_plain_doubles() && detail::sin_in_doubles(x, 0, result)) {
      return result;
    }
  }
  return detail::find_whole_sin(x);
}
template <class T> HEADSTART_COLD constexpr T find_exact_cos(T x) noexcept {
  if (!detail::is_finite(x)) {
    return not_a_number<T>;
  }
  const auto size = detail::widen<words_for<T>>(detail::absolute(x));
  return detail::nearest<T>(detail::turn_sine(detail::take_quarters(size), 1));
}
template <class T> HEADSTART_COLD constexpr T find_whole_cos(T x) noexcept {
  if constexpr (mantissa_bits<T> <= 53) {
    T result{};
    if (detail::sin_quickly(x, 1, result)) {
      return result;
    }
  }
  return detail::find_exact_cos(x);
}
template <class T> constexpr T find_cos(T x) noexcept {
  if constexpr (mantissa_bits<T> <= 53) {
    T result{};
    if (detail::has_plain_doubles() && detail::sin_in_doubles(x, 1, result)) {
      return result;
    }
  }
  return detail::find_whole_cos(x);
}
template <class T> constexpr T find_tan(T x) noexcept {
  if (x == 0 || !detail::is_finite(x)) {
    return x == 0 ? x : not_a_number<T>;
  }
  const auto size = detail::widen<words_for<T>>(detail::absolute(x));
  const auto angle = detail::take_quarters(size);
  const auto result = detail::turn_sine(angle, 0) / detail::turn_sine(angle, 1);
  return detail::nearest<T>(x < 0 ? -result : result);
}

/// The other short side of a right triangle, of which one is x and the long one
/// is 1.
template <int Words>
constexpr wide_float<Words> other_side(const wide_float<Words> &x) noexcept {
  return detail::square_root((wide_one<Words> - x) * (wide_one<Words> + x));
}

template <class T> constexpr T find_asin(T x) noexcept {
  if (detail::is_nan(x) || detail::absolute(x) > 1) {
    return not_a_number<T>;
  }
  if (x == 0) {
    return x;
  }
  const auto size = detail::widen<words_for<T>>(detail::absolute(x));
  const auto result = detail::angle(size, detail::other_side(size));
  return detail::nearest<T>(x < 0 ? -result : result);
}
template <class T> constexpr T find_acos(T x) noexcept {
  if (detail::is_nan(x) || detail::absolute(x) > 1) {
    return not_a_number<T>;
  }
  const auto size = detail::widen<words_for<T>>(detail::absolute(x));
  const auto result = detail::angle(detail::other_side(size), size);
  return detail::nearest<T>(x < 0 ? half_pi<words_for<T>> * 2 - result
                                  : result);
}

/// The angle of the point (x, y) from the x axis, which goes around once.
template <class T> constexpr T find_atan2(T y, T x) noexcept {
  if (detail::is_nan(x) || detail::is_nan(y)) {
    return not_a_number<T>;
  }
  constexpr int words = words_for<T>;
  wide_float<words> up;
  wide_float<words> along;
  if (detail::is_finite(x) && detail::is_finite(y)) {
    up = detail::widen<words>(detail::absolute(y));
    along = detail::widen<words>(detail::absolute(x));
  } else {
    // Only what is infinite counts, and both are equally large then.
    up = detail::make_wide<words>(detail::is_finite(y) ? 0 : 1);
    along = detail::make_wide<words>(detail::is_finite(x) ? 0 : 1);
  }
  wide_float<words> result;
  if (y != 0) {
    result = detail::angle(up, along);
  }
  if (detail::is_negative(x)) {
    result = half_pi<words> * 2 - result;
  }
  result.negative = detail::is_negative(y);
  return detail::nearest<T>(result);
}
template <class T> constexpr T find_atan(T x) noexcept {
  return x == 0 || detail::is_nan(x) ? x : detail::find_atan2(x, T(1));
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

#ifndef HEADSTART_DETAIL_SATURATING_HPP
#define HEADSTART_DETAIL_SATURATING_HPP

#include "arithmetic.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Sums, differences, products and quotients that stop at the end of a type.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
/// Whether T is a whole number that somebody counts with, and not a character
/// or a bool.
template <class T>
inline constexpr bool saturates =
    is_integer<T> && !is_one_of<T, bool, char, wchar_t,
#ifdef __cpp_char8_t
                                char8_t,
#endif
                                char16_t, char32_t>;
/// The end of a type on the side of zero, or the other one.
template <class T> constexpr T end_of_type(bool is_negative) noexcept {
  using digits = unsigned_of<T>;
  constexpr auto largest =
      static_cast<digits>(static_cast<digits>(-1) >> (has_sign<T> ? 1U : 0U));
  return static_cast<T>(is_negative ? static_cast<digits>(~largest) : largest);
}
} // namespace detail

/// a + b, or the nearest number that a T can hold.
template <class T, enable_if_t<detail::saturates<T>, int> = 0>
[[nodiscard]] constexpr T saturating_add(T a, T b) noexcept {
  using digits = detail::unsigned_of<T>;
  const auto sum = static_cast<T>(
      static_cast<digits>(static_cast<digits>(a) + static_cast<digits>(b)));
  // Without a sign a sum that is too large is less than its parts. With one it
  // goes the wrong way.
  const bool is_wrong = detail::has_sign<T> ? (b < 0) != (sum < a) : sum < a;
  return is_wrong ? detail::end_of_type<T>(detail::has_sign<T> && b < 0) : sum;
}
/// a - b, or the nearest number that a T can hold.
template <class T, enable_if_t<detail::saturates<T>, int> = 0>
[[nodiscard]] constexpr T saturating_sub(T a, T b) noexcept {
  using digits = detail::unsigned_of<T>;
  const auto left = static_cast<T>(
      static_cast<digits>(static_cast<digits>(a) - static_cast<digits>(b)));
  if constexpr (detail::has_sign<T>) {
    return (b > 0) != (left < a) ? detail::end_of_type<T>(b > 0) : left;
  } else {
    return a < b ? T(0) : left;
  }
}
/// a * b, or the nearest number that a T can hold.
template <class T, enable_if_t<detail::saturates<T>, int> = 0>
[[nodiscard]] constexpr T saturating_mul(T a, T b) noexcept {
  const bool is_negative = detail::has_sign<T> && (a < 0) != (b < 0);
#if HEADSTART_MSVC
  using digits = detail::unsigned_of<T>;
  const auto x = static_cast<digits>(a < 0 ? digits(0) - static_cast<digits>(a)
                                           : static_cast<digits>(a));
  const auto y = static_cast<digits>(b < 0 ? digits(0) - static_cast<digits>(b)
                                           : static_cast<digits>(b));
  const auto end = static_cast<digits>(detail::end_of_type<T>(is_negative));
  const auto most = static_cast<digits>(is_negative ? digits(0) - end : end);
  if (y != 0 && x > most / y) {
    return detail::end_of_type<T>(is_negative);
  }
  return static_cast<T>(
      static_cast<digits>(static_cast<digits>(a) * static_cast<digits>(b)));
#else
  T product = 0;
  return __builtin_mul_overflow(a, b, &product)
             ? detail::end_of_type<T>(is_negative)
             : product;
#endif
}
/// a / b, or the largest number if the smallest one is divided by -1.
template <class T, enable_if_t<detail::saturates<T>, int> = 0>
[[nodiscard]] constexpr T saturating_div(T a, T b) noexcept {
  if constexpr (detail::has_sign<T>) {
    if (b == -1 && a == detail::end_of_type<T>(true)) {
      return detail::end_of_type<T>(false);
    }
  }
  return static_cast<T>(a / b);
}
/// The same number as another type, or the nearest one that it can hold.
template <
    class To, class From,
    enable_if_t<detail::saturates<To> && detail::saturates<From>, int> = 0>
[[nodiscard]] constexpr To saturating_cast(From value) noexcept {
  const bool is_negative = detail::has_sign<From> && value < 0;
  if constexpr (!detail::has_sign<To>) {
    if (is_negative) {
      return To(0);
    }
  }
  const auto result = static_cast<To>(value);
  // It is the same number if it comes back unchanged with the same sign.
  const bool is_same = static_cast<From>(result) == value &&
                       (detail::has_sign<To> && result < 0) == is_negative;
  return is_same ? result : detail::end_of_type<To>(is_negative);
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

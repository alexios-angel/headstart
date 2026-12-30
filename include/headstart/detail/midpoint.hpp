#ifndef HEADSTART_DETAIL_MIDPOINT_HPP
#define HEADSTART_DETAIL_MIDPOINT_HPP

#include "arithmetic.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The middle between two numbers or two places.

namespace headstart {
inline namespace HEADSTART_ABI {

/// The middle between two whole numbers. If there are two of them, it is the
/// one that is nearer to the first number.
template <class T,
          enable_if_t<detail::is_integer<T> && !is_same_v<T, bool>, int> = 0>
[[nodiscard]] constexpr T midpoint(T a, T b) noexcept {
  using digits = detail::unsigned_of<T>;
  const bool goes_down = b < a;
  const auto low = static_cast<digits>(goes_down ? b : a);
  const auto high = static_cast<digits>(goes_down ? a : b);
  const auto half = static_cast<digits>(static_cast<digits>(high - low) / 2);
  return static_cast<T>(goes_down ? static_cast<digits>(high - half)
                                  : static_cast<digits>(low + half));
}
/// The middle between two numbers with a fraction, rounded at most once.
template <class T, enable_if_t<detail::is_float<T>, int> = 0>
[[nodiscard]] constexpr T midpoint(T a, T b) noexcept {
  // The half of a large number is exact, but the sum of two may be too large.
  // The half of a tiny one isn't, but the sum of two is.
  const bool are_large = (a > 1 || a < -1) && (b > 1 || b < -1);
  return are_large ? (a / 2) + (b / 2) : (a + b) / 2;
}
/// The element in the middle between two of the same array. If there are two of
/// them, it is the one that is nearer to the first place.
template <class T, enable_if_t<sizeof(T) != 0, int> = 0>
[[nodiscard]] constexpr T *midpoint(T *a, T *b) noexcept {
  return a + ((b - a) / 2);
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

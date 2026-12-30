#ifndef HEADSTART_DETAIL_GCD_HPP
#define HEADSTART_DETAIL_GCD_HPP

#include "arithmetic.hpp"
#include "bits.hpp"
#include "common_type.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The greatest number that divides two others, and the least that both divide.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
/// A number without its sign, as a U. That works for the smallest one, too.
template <class U, class T> constexpr U without_sign(T value) noexcept {
  return static_cast<U>(value < T(0) ? U(0) - static_cast<U>(value)
                                     : static_cast<U>(value));
}
/// The greatest number that divides both. In a constant the fewest steps are
/// the best ones. A processor divides slowly, but takes all twos out of a
/// number at once.
template <class U> constexpr U find_gcd(U a, U b) noexcept {
  if (a == 0 || b == 0) {
    return static_cast<U>(a | b);
  }
  if (__builtin_is_constant_evaluated() || sizeof(U) > sizeof(uint64)) {
    while (b != 0) {
      const auto rest = static_cast<U>(a % b);
      a = b;
      b = rest;
    }
    return a;
  }
  uint64 x = a;
  uint64 y = b;
  const int twos = detail::trailing_zeros(x | y);
  x >>= static_cast<unsigned>(detail::trailing_zeros(x));
  y >>= static_cast<unsigned>(detail::trailing_zeros(y));
  while (x != y) {
    // Both are odd, so their difference isn't. It has the same twos whatever
    // its sign is, so nobody has to wait for that.
    const uint64 difference = y - x;
    const uint64 turned = x - y;
    const auto shift =
        static_cast<unsigned>(detail::trailing_zeros(difference));
    const bool less = y < x;
    x = less ? y : x;
    y = (less ? turned : difference) >> shift;
  }
  return static_cast<U>(x << static_cast<unsigned>(twos));
}
template <class T>
inline constexpr bool has_divisors =
    is_integer<remove_cv_t<T>> && !is_same_v<remove_cv_t<T>, bool>;
} // namespace detail

/// The greatest number that divides both. For two zeros it is 0.
template <class A, class B, class... Never>
[[nodiscard]] constexpr common_type_t<A, B>
gcd(A a, B b, detail::never<Never>...) noexcept {
  static_assert(detail::has_divisors<A> && detail::has_divisors<B>,
                "gcd is for whole numbers");
  using result = common_type_t<A, B>;
  using digits = detail::unsigned_of<result>;
  return static_cast<result>(detail::find_gcd(detail::without_sign<digits>(a),
                                              detail::without_sign<digits>(b)));
}
/// The least number that both divide, which has to fit into the result. If one
/// of them is 0, it is 0.
template <class A, class B, class... Never>
[[nodiscard]] constexpr common_type_t<A, B>
lcm(A a, B b, detail::never<Never>...) noexcept {
  static_assert(detail::has_divisors<A> && detail::has_divisors<B>,
                "lcm is for whole numbers");
  using result = common_type_t<A, B>;
  using digits = detail::unsigned_of<result>;
  const auto x = detail::without_sign<digits>(a);
  const auto y = detail::without_sign<digits>(b);
  if (x == 0 || y == 0) {
    return result(0);
  }
  return static_cast<result>(static_cast<digits>(x / detail::find_gcd(x, y)) *
                             y);
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

#ifndef HEADSTART_UTILITY_HPP
#define HEADSTART_UTILITY_HPP

#include "detail/arithmetic.hpp"
#include "detail/pair.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Small tools for every day: move, swap, pair, lists of numbers, safe
/// comparisons of whole numbers.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Gives an object a new value and returns the old one.
template <class T, class U = T, class... Never>
constexpr T exchange(T &object, U &&value, detail::never<Never>...) noexcept(
    is_nothrow_move_constructible_v<T> && detail::assigns_quietly<T &, U>) {
  T old(static_cast<T &&>(object));
  object = static_cast<U &&>(value);
  return old;
}

/// The same object, only to be read.
template <class T, class... Never>
[[nodiscard]] constexpr const T &as_const(T &value,
                                          detail::never<Never>...) noexcept {
  return value;
}
template <class T, class... Never>
void as_const(const T &&, detail::never<Never>...) = delete;

/// Moves only if that can't throw, or if the type can't be copied.
template <class T, class... Never>
[[nodiscard]] constexpr conditional_t<!is_nothrow_move_constructible_v<T> &&
                                          __is_constructible(T, const T &),
                                      const T &, T &&>
move_if_noexcept(T &value, detail::never<Never>...) noexcept {
  return static_cast<T &&>(value);
}

/// A member with the reference and const of the object to which it belongs.
template <class T, class U, class... Never>
[[nodiscard]] constexpr auto forward_like(U &&member,
                                          detail::never<Never>...) noexcept
    -> conditional_t<
        is_lvalue_reference_v<T &&>,
        detail::copy_const<remove_reference_t<T>, remove_reference_t<U>> &,
        detail::copy_const<remove_reference_t<T>, remove_reference_t<U>> &&> {
  return static_cast<conditional_t<
      is_lvalue_reference_v<T &&>,
      detail::copy_const<remove_reference_t<T>, remove_reference_t<U>> &,
      detail::copy_const<remove_reference_t<T>, remove_reference_t<U>> &&>>(
      member);
}

/// The number behind an enum.
template <class T>
[[nodiscard]] constexpr __underlying_type(T) to_underlying(T value) noexcept {
  return static_cast<__underlying_type(T)>(value);
}

/// Says that no program gets here, so the compiler needn't care what would
/// happen then.
[[noreturn]] inline void unreachable() {
#if HEADSTART_MSVC
  __assume(false);
#else
  __builtin_unreachable();
#endif
}

namespace detail {
template <class T>
inline constexpr bool is_counting =
    is_integer<remove_cv_t<T>> && !is_same_v<remove_cv_t<T>, bool> &&
    !is_same_v<remove_cv_t<T>, char> && !is_same_v<remove_cv_t<T>, wchar_t> &&
#ifdef __cpp_char8_t
    !is_same_v<remove_cv_t<T>, char8_t> &&
#endif
    !is_same_v<remove_cv_t<T>, char16_t> &&
    !is_same_v<remove_cv_t<T>, char32_t>;
template <class T> inline constexpr bool has_sign = static_cast<T>(-1) < T(0);
} // namespace detail

/// Compares two whole numbers by their values: -1 isn't equal to any number
/// without a sign.
template <class T, class U>
[[nodiscard]] constexpr bool cmp_equal(T a, U b) noexcept {
  static_assert(detail::is_counting<T> && detail::is_counting<U>,
                "cmp_equal is for whole numbers");
  if constexpr (detail::has_sign<T> == detail::has_sign<U>) {
    return a == b;
  } else if constexpr (detail::has_sign<T>) {
    return a >= 0 && static_cast<detail::unsigned_of<T>>(a) == b;
  } else {
    return b >= 0 && a == static_cast<detail::unsigned_of<U>>(b);
  }
}
template <class T, class U>
[[nodiscard]] constexpr bool cmp_less(T a, U b) noexcept {
  static_assert(detail::is_counting<T> && detail::is_counting<U>,
                "cmp_less is for whole numbers");
  if constexpr (detail::has_sign<T> == detail::has_sign<U>) {
    return a < b;
  } else if constexpr (detail::has_sign<T>) {
    return a < 0 || static_cast<detail::unsigned_of<T>>(a) < b;
  } else {
    return b >= 0 && a < static_cast<detail::unsigned_of<U>>(b);
  }
}
template <class T, class U>
[[nodiscard]] constexpr bool cmp_not_equal(T a, U b) noexcept {
  return !headstart::cmp_equal(a, b);
}
template <class T, class U>
[[nodiscard]] constexpr bool cmp_greater(T a, U b) noexcept {
  return headstart::cmp_less(b, a);
}
template <class T, class U>
[[nodiscard]] constexpr bool cmp_less_equal(T a, U b) noexcept {
  return !headstart::cmp_less(b, a);
}
template <class T, class U>
[[nodiscard]] constexpr bool cmp_greater_equal(T a, U b) noexcept {
  return !headstart::cmp_less(a, b);
}

/// Whether a T can hold this number.
template <class T, class U>
[[nodiscard]] constexpr bool in_range(U value) noexcept {
  static_assert(detail::is_counting<T> && detail::is_counting<U>,
                "in_range is for whole numbers");
  constexpr auto largest = static_cast<detail::unsigned_of<T>>(
      static_cast<detail::unsigned_of<T>>(-1) >> detail::has_sign<T>);
  if constexpr (detail::has_sign<T>) {
    return headstart::cmp_less_equal(
               static_cast<T>(-static_cast<T>(largest) - 1), value) &&
           headstart::cmp_less_equal(value, largest);
  } else {
    return value >= 0 && headstart::cmp_less_equal(value, largest);
  }
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

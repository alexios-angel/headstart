#ifndef HEADSTART_EXPECTED_HPP
#define HEADSTART_EXPECTED_HPP

#include "detail/expected.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// A value, or the error that came in its place.

HEADSTART_EXTENSIONS_ON

namespace headstart {
inline namespace HEADSTART_ABI {

template <class T, class E, class U, class G>
[[nodiscard]] constexpr auto operator==(const expected<T, E> &a,
                                        const expected<U, G> &b)
    -> decltype(detail::as_bool(*a == *b) &&
                detail::as_bool(a.error() == b.error())) {
  if (a.has_value() != b.has_value()) {
    return false;
  }
  return a.has_value() ? detail::as_bool(*a == *b)
                       : detail::as_bool(a.error() == b.error());
}
template <class E, class G>
[[nodiscard]] constexpr auto operator==(const expected<void, E> &a,
                                        const expected<void, G> &b)
    -> decltype(detail::as_bool(a.error() == b.error())) {
  return a.has_value() == b.has_value() &&
         (a.has_value() || detail::as_bool(a.error() == b.error()));
}
template <class T, class E, class U,
          enable_if_t<!detail::is_expected<U> && !detail::is_unexpected<U> &&
                          !detail::is_void<T>,
                      int> = 0>
[[nodiscard]] constexpr auto operator==(const expected<T, E> &a, const U &b)
    -> decltype(detail::as_bool(*a == b)) {
  return a.has_value() && detail::as_bool(*a == b);
}
template <class T, class E, class G>
[[nodiscard]] constexpr auto operator==(const expected<T, E> &a,
                                        const unexpected<G> &b)
    -> decltype(detail::as_bool(a.error() == b.error())) {
  return !a.has_value() && detail::as_bool(a.error() == b.error());
}
#if !HEADSTART_SPACESHIP
template <class T, class E, class U,
          enable_if_t<!detail::is_expected<U>, int> = 0>
[[nodiscard]] constexpr auto operator==(const U &a, const expected<T, E> &b)
    -> decltype(b == a) {
  return b == a;
}
template <class T, class E, class U>
[[nodiscard]] constexpr auto operator!=(const expected<T, E> &a, const U &b)
    -> decltype(a == b) {
  return !(a == b);
}
template <class T, class E, class U,
          enable_if_t<!detail::is_expected<U>, int> = 0>
[[nodiscard]] constexpr auto operator!=(const U &a, const expected<T, E> &b)
    -> decltype(b == a) {
  return !(b == a);
}
#endif

} // namespace HEADSTART_ABI
} // namespace headstart

HEADSTART_EXTENSIONS_OFF

#endif

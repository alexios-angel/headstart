#ifndef HEADSTART_INITIALIZER_LIST_HPP
#define HEADSTART_INITIALIZER_LIST_HPP

#include "config.hpp"
#include "detail/initializer_list.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The type of `{1, 2, 3}`. The compiler knows it by name, so it is the one of
/// std.

namespace headstart {
inline namespace HEADSTART_ABI {
using std::initializer_list;

namespace detail {
template <class> class never; // core.hpp says what it is for.
} // namespace detail

/// The first element of a list, and the place behind the last one.
template <class T, class... Never>
[[nodiscard]] constexpr const T *begin(initializer_list<T> list,
                                       detail::never<Never>...) noexcept {
  return list.begin();
}
template <class T, class... Never>
[[nodiscard]] constexpr const T *end(initializer_list<T> list,
                                     detail::never<Never>...) noexcept {
  return list.end();
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

#ifndef HEADSTART_DETAIL_SHIFT_HPP
#define HEADSTART_DETAIL_SHIFT_HPP

#include "size.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Whether two places are one. In a constant, GCC before 12 can't compare
/// places of different objects, and then they aren't.
template <class T>
constexpr bool is_same_place(const T *a, const T *b) noexcept {
#if HEADSTART_GCC && HEADSTART_GCC < 12
  return __builtin_constant_p(a == b) && a == b;
#else
  return a == b;
#endif
}
/// Moves elements in a constant to a place that may overlap. They have to be
/// trivially copyable.
template <class T>
constexpr void shift_in_constant(T *to, const T *from, size_t count) noexcept {
#ifdef __clang__
  __builtin_memmove(static_cast<void *>(to), from, count * sizeof(T));
#else
  // < can't compare places of two rows, but == can.
  size_t before = 0;
  while (before != count && !detail::is_same_place<T>(from + before, to)) {
    ++before;
  }
  for (size_t i = 0; i < count; ++i) {
    const size_t at = before == count ? i : count - 1 - i;
    to[at] = from[at];
  }
#endif
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

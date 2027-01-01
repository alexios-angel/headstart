#ifndef HEADSTART_DETAIL_ADVANCE_HPP
#define HEADSTART_DETAIL_ADVANCE_HPP

#include "iterator_traits.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Steps of an iterator: at once where it can jump, or one by one.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
/// Moves an iterator by a number of steps, whose type is one that it takes.
template <class It, class Count> constexpr void walk(It &it, Count count) {
  if constexpr (level_of<It> >= level::random_access) {
    it += count;
  } else if constexpr (level_of<It> >= level::bidirectional) {
    for (; count > 0; --count) {
      ++it;
    }
    for (; count < 0; ++count) {
      --it;
    }
  } else {
    for (; count > 0; --count) {
      ++it;
    }
  }
}
} // namespace detail

/// Moves an iterator by a number of steps, which may be negative if it can go
/// back.
template <class It, class Distance, class... Never>
constexpr void advance(It &it, Distance count, detail::never<Never>...) {
  detail::walk(it, static_cast<detail::iter_difference<It>>(count));
}

/// How many steps lead from the first iterator to the last.
template <class It, class... Never>
[[nodiscard]] constexpr detail::iter_difference<It>
distance(It first, It last, detail::never<Never>...) {
  if constexpr (detail::level_of<It> >= detail::level::random_access) {
    return last - first;
  } else {
    detail::iter_difference<It> count = 0;
    for (; first != last; ++first) {
      ++count;
    }
    return count;
  }
}

/// The iterator that is some steps after this one.
template <class It, class... Never>
[[nodiscard]] constexpr It next(It it, detail::iter_difference<It> count = 1,
                                detail::never<Never>...) {
  headstart::advance(it, count);
  return it;
}
/// The iterator that is some steps before this one.
template <class It, class... Never>
[[nodiscard]] constexpr It prev(It it, detail::iter_difference<It> count = 1,
                                detail::never<Never>...) {
  headstart::advance(it, -count);
  return it;
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

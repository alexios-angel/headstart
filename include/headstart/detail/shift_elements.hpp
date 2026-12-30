#ifndef HEADSTART_DETAIL_SHIFT_ELEMENTS_HPP
#define HEADSTART_DETAIL_SHIFT_ELEMENTS_HPP

#include "advance.hpp"
#include "copy.hpp"
#include "rotate.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Moving all elements of a range by some places. Those that leave it are lost.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Moves all elements this many places to the front. Returns the end of those
/// that are still there. Nothing moves if none would be left.
template <class It, class... Never>
constexpr It shift_left(It first, It last, detail::iter_difference<It> places,
                        detail::never<Never>...) {
  if (places == 0) {
    return last;
  }
  if constexpr (detail::level_of<It> >= detail::level::random_access) {
    if (places >= last - first) {
      return first;
    }
    return headstart::move(first + places, last, first);
  } else {
    It from = first;
    for (; places > 0 && from != last; --places) {
      ++from;
    }
    return from == last ? first : headstart::move(from, last, first);
  }
}
/// Moves all elements this many places to the back. Returns the first of those
/// that are still there. Nothing moves if none would be left.
template <class It, class... Never>
constexpr It shift_right(It first, It last, detail::iter_difference<It> places,
                         detail::never<Never>...) {
  if (places == 0) {
    return first;
  }
  const auto count = headstart::distance(first, last);
  if (places >= count) {
    return last;
  }
  It end = first;
  headstart::advance(end,
                     static_cast<detail::iter_difference<It>>(count - places));
  if constexpr (detail::level_of<It> >= detail::level::bidirectional) {
    return headstart::move_backward(first, end, last);
  } else {
    // Without a way back the ones at the end go round to the front.
    return headstart::rotate(first, end, last);
  }
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

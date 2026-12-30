#ifndef HEADSTART_DETAIL_SHIFT_ELEMENTS_HPP
#define HEADSTART_DETAIL_SHIFT_ELEMENTS_HPP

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
namespace detail {
/// Moves all elements to the back, the first one to `begin`. Without a way back
/// each of them waits at the front until its new place comes. Then it changes
/// places with the element there, which is the next one to wait.
template <class It> constexpr void shift_in_turns(It first, It begin, It last) {
  It waiting = first;
  for (It to = begin; to != last; ++to) {
    detail::swap_places(waiting, to);
    if (++waiting == begin) {
      waiting = first;
    }
  }
}
} // namespace detail
/// Moves all elements this many places to the back. Returns the first of those
/// that are still there. Nothing moves if none would be left.
template <class It, class... Never>
constexpr It shift_right(It first, It last, detail::iter_difference<It> places,
                         detail::never<Never>...) {
  if (places == 0) {
    return first;
  }
  if constexpr (detail::level_of<It> >= detail::level::random_access) {
    if (places >= last - first) {
      return last;
    }
    return headstart::move_backward(first, last - places, last);
  } else if constexpr (detail::level_of<It> == detail::level::bidirectional) {
    It end = last;
    for (; places > 0 && end != first; --places) {
      --end;
    }
    return end == first ? last : headstart::move_backward(first, end, last);
  } else {
    It begin = first;
    for (; places > 0 && begin != last; --places) {
      ++begin;
    }
    detail::shift_in_turns(first, begin, last);
    return begin;
  }
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

#ifndef HEADSTART_DETAIL_SELECT_HPP
#define HEADSTART_DETAIL_SELECT_HPP

#include "heap.hpp"
#include "sort.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Sorting only as much of a range as somebody wants to know.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
/// Moves the element to `nth` that would be there if all were in order. The
/// range is split as sort() does it, but only the side with that place is
/// looked at again.
template <bool Light, class It, class Compare>
constexpr void select(It first, It nth, It last, Compare &less) {
  int chances = detail::chances_for(last - first);
  bool is_first = true;
  while (last - first > few_left<Light>) {
    if (nth < first) {
      return; // It is one of those that skip_equal() left behind.
    }
    const auto count = last - first;
    if (chances == 0) {
      heap<It, Compare>(first, last, less).sort_any();
      return;
    }
    int ups = 0;
    const It middle = detail::guess_middle(first, count, ups, less);
    detail::swap_places(first, middle);
    if (!is_first && detail::skip_equal<Light>(first, last, less)) {
      continue;
    }
    const It pivot = detail::place_pivot<Light>(first, last, ups, less);
    if (nth == pivot) {
      return;
    }
    chances -=
        (headstart::min)(pivot - first, last - pivot) < count / 8 ? 1 : 0;
    if (nth < pivot) {
      last = pivot;
    } else {
      first = pivot;
      ++first;
      is_first = false;
    }
  }
  detail::finish_sorting<Light>(first, last, less);
}
} // namespace detail

/// Moves the element to `nth` that would be there if all were in order. None
/// before it is greater, and none behind it is less.
template <class It, class Compare, class... Never>
constexpr void nth_element(It first, It nth, It last, Compare less,
                           detail::never<Never>...) {
  if (nth == last) {
    return;
  }
  if constexpr (detail::is_light<It>) {
    if (!__builtin_is_constant_evaluated()) {
      auto *const begin = __builtin_addressof(*first);
      detail::select<true>(begin, begin + (nth - first), begin + (last - first),
                           less);
      return;
    }
  }
  detail::select<false>(first, nth, last, less);
}
template <class It, class... Never>
constexpr void nth_element(It first, It nth, It last, detail::never<Never>...) {
  headstart::nth_element(first, nth, last, detail::by_less());
}

/// Moves the smallest elements to the part before `middle` and puts them in
/// order. The others follow in any order.
template <class It, class Compare, class... Never>
constexpr void partial_sort(It first, It middle, It last, Compare less,
                            detail::never<Never>...) {
  if (first == middle) {
    return;
  }
  // The largest of those that are kept is at the front of a heap. Few elements
  // are less than that one.
  detail::heap<It, Compare> kept(first, middle, less);
  kept.make();
  for (It it = middle; it != last; ++it) {
    if (detail::truth(less(*it, *first))) {
      kept.replace_top(it);
    }
  }
  detail::sort_range(first, middle, less);
}
template <class It, class... Never>
constexpr void partial_sort(It first, It middle, It last,
                            detail::never<Never>...) {
  headstart::partial_sort(first, middle, last, detail::by_less());
}

namespace detail {
/// Copies the smallest elements in order, as many as there is room for. Returns
/// the end of the copies. If there is any room, `first` goes on to the end. One
/// comparison is for an element and a copy, and the other one for two copies.
template <class In, class S, class It, class CompareBoth, class Compare>
constexpr It copy_smallest(In &first, const S &last, It to, It to_end,
                           CompareBoth less_than_copy, Compare less) {
  It end = to;
  for (; first != last && end != to_end; ++first) {
    *end = *first;
    ++end;
  }
  if (to == end) {
    return end;
  }
  heap<It, Compare> kept(to, end, less);
  kept.make();
  for (; first != last; ++first) {
    if (detail::truth(less_than_copy(*first, *to))) {
      *to = *first;
      kept.settle(0);
    }
  }
  detail::sort_range(to, end, less);
  return end;
}
} // namespace detail
/// Copies the smallest elements in order, as many as there is room for. Returns
/// the end of the copies.
template <class In, class It, class Compare, class... Never>
constexpr It partial_sort_copy(In first, In last, It to, It to_end,
                               Compare less, detail::never<Never>...) {
  return detail::copy_smallest(first, last, to, to_end, less, less);
}
template <class In, class It, class... Never>
constexpr It partial_sort_copy(In first, In last, It to, It to_end,
                               detail::never<Never>...) {
  return headstart::partial_sort_copy(first, last, to, to_end,
                                      detail::by_less());
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

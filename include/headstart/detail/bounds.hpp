#ifndef HEADSTART_DETAIL_BOUNDS_HPP
#define HEADSTART_DETAIL_BOUNDS_HPP

#include "advance.hpp"
#include "predicates.hpp"
#include "unforeseen.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Searching in a range that is in order. Each step halves what is left.

namespace headstart {
inline namespace HEADSTART_ABI {

// Only its name is needed here. <algorithm> has all of it.
template <class First, class Second> struct pair;

namespace detail {
/// The same as find_border(), for iterators that can't jump.
template <class It, class Count, class Test>
constexpr It find_border_by_steps(It first, Count count, Test &holds) {
  while (count > 0) {
    const auto half = static_cast<Count>(count / 2);
    It middle = first;
    detail::walk(middle, half);
    if (holds(middle)) {
      first = ++middle;
      count = static_cast<Count>(count - half - 1);
    } else {
      count = half;
    }
  }
  return first;
}
/// The first place where a test of an iterator fails. It holds everywhere
/// before that place, and nowhere behind it.
template <class It, class Count, class Test>
constexpr It find_border(It first, Count count, Test holds) {
  if constexpr (level_of<It> < level::random_access) {
    return detail::find_border_by_steps(first, count, holds);
  } else {
    while (count > 0) {
      // Whatever the answer is, half of them are left. If they are an even
      // number, the one in the middle may be asked again.
      const auto half = static_cast<Count>(count / 2);
      const auto rest = static_cast<size_t>(count - half);
      first +=
          static_cast<Count>(detail::unforeseen(holds(first + half), rest));
      count = half;
    }
    return first;
  }
}
/// The value may be an element. Then the comparison gets both as they are in
/// the range, because not everybody writes one that takes a const element.
template <class It, class Count, class T, class Compare>
constexpr It find_lower(It first, Count count, T &&value, Compare &less) {
  return detail::find_border(first, count, [&](const It &it) {
    return detail::truth(less(*it, value));
  });
}
template <class It, class Count, class T, class Compare>
constexpr It find_upper(It first, Count count, T &&value, Compare &less) {
  return detail::find_border(first, count, [&](const It &it) {
    return !detail::truth(less(value, *it));
  });
}
/// All elements that are neither less nor greater than a value. The first test
/// is for an element and the value, and the other one for these two in turn.
template <class It, class Count, class T, class Less, class Greater>
constexpr pair<It, It> find_both(It first, Count count, const T &value,
                                 Less &is_less, Greater &is_greater) {
  while (count > 0) {
    const auto half = static_cast<Count>(count / 2);
    It middle = first;
    detail::walk(middle, half);
    if (detail::truth(is_less(*middle, value))) {
      first = ++middle;
      count = static_cast<Count>(count - half - 1);
    } else if (detail::truth(is_greater(value, *middle))) {
      count = half;
    } else {
      // One of them is found, and both ends are searched from here.
      const It begin = detail::find_lower(first, half, value, is_less);
      const auto behind = static_cast<Count>(count - half - 1);
      return pair<It, It>(
          begin, detail::find_upper(++middle, behind, value, is_greater));
    }
  }
  return pair<It, It>(first, first);
}
} // namespace detail

/// The first element of a sorted range that isn't less than a value: the first
/// place where the value could be inserted.
template <class It, class T, class Compare, class... Never>
[[nodiscard]] constexpr It lower_bound(It first, It last, const T &value,
                                       Compare less, detail::never<Never>...) {
  return detail::find_lower(first, headstart::distance(first, last), value,
                            less);
}
template <class It, class T = detail::iter_value<It>, class... Never>
[[nodiscard]] constexpr It lower_bound(It first, It last, const T &value,
                                       detail::never<Never>...) {
  return headstart::lower_bound(first, last, value, detail::by_less());
}

/// The first element of a sorted range that is greater than a value: the last
/// place where the value could be inserted.
template <class It, class T, class Compare, class... Never>
[[nodiscard]] constexpr It upper_bound(It first, It last, const T &value,
                                       Compare less, detail::never<Never>...) {
  return detail::find_upper(first, headstart::distance(first, last), value,
                            less);
}
template <class It, class T = detail::iter_value<It>, class... Never>
[[nodiscard]] constexpr It upper_bound(It first, It last, const T &value,
                                       detail::never<Never>...) {
  return headstart::upper_bound(first, last, value, detail::by_less());
}

/// All elements of a sorted range that are neither less nor greater than a
/// value, as a pair of iterators: lower_bound() and upper_bound() at once.
template <class It, class T, class Compare, class... Never>
[[nodiscard]] constexpr pair<It, It> equal_range(It first, It last,
                                                 const T &value, Compare less,
                                                 detail::never<Never>...) {
  return detail::find_both(first, headstart::distance(first, last), value, less,
                           less);
}
template <class It, class T = detail::iter_value<It>, class... Never>
[[nodiscard]] constexpr pair<It, It>
equal_range(It first, It last, const T &value, detail::never<Never>...) {
  return headstart::equal_range(first, last, value, detail::by_less());
}

/// Whether a sorted range has an element that is neither less nor greater than
/// a value.
template <class It, class T, class Compare, class... Never>
[[nodiscard]] constexpr bool binary_search(It first, It last, const T &value,
                                           Compare less,
                                           detail::never<Never>...) {
  const It found =
      detail::find_lower(first, headstart::distance(first, last), value, less);
  return found != last && !detail::truth(less(value, *found));
}
template <class It, class T = detail::iter_value<It>, class... Never>
[[nodiscard]] constexpr bool binary_search(It first, It last, const T &value,
                                           detail::never<Never>...) {
  return headstart::binary_search(first, last, value, detail::by_less());
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

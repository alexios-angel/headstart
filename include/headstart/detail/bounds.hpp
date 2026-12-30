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
template <class It, class Test>
constexpr It find_border_by_steps(It first, iter_difference<It> count,
                                  Test &holds) {
  using difference = iter_difference<It>;
  while (count > 0) {
    const auto half = static_cast<difference>(count / 2);
    It middle = first;
    headstart::advance(middle, half);
    if (holds(middle)) {
      first = ++middle;
      count = static_cast<difference>(count - half - 1);
    } else {
      count = half;
    }
  }
  return first;
}
/// The first place where a test of an iterator fails. It holds everywhere
/// before that place, and nowhere behind it.
template <class It, class Test>
constexpr It find_border(It first, iter_difference<It> count, Test holds) {
  using difference = iter_difference<It>;
  if constexpr (level_of<It> < level::random_access) {
    return detail::find_border_by_steps(first, count, holds);
  } else {
    while (count > 0) {
      // Whatever the answer is, half of them are left. If they are an even
      // number, the one in the middle may be asked again.
      const auto half = static_cast<difference>(count / 2);
      const auto rest = static_cast<size_t>(count - half);
      first += static_cast<difference>(
          detail::unforeseen(holds(first + half), rest));
      count = half;
    }
    return first;
  }
}
template <class It, class T, class Compare>
constexpr It find_lower(It first, iter_difference<It> count, const T &value,
                        Compare &less) {
  return detail::find_border(first, count, [&](const It &it) {
    return detail::truth(less(*it, value));
  });
}
template <class It, class T, class Compare>
constexpr It find_upper(It first, iter_difference<It> count, const T &value,
                        Compare &less) {
  return detail::find_border(first, count, [&](const It &it) {
    return !detail::truth(less(value, *it));
  });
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
  using difference = detail::iter_difference<It>;
  auto count = headstart::distance(first, last);
  while (count > 0) {
    const auto half = static_cast<difference>(count / 2);
    It middle = first;
    headstart::advance(middle, half);
    if (detail::truth(less(*middle, value))) {
      first = ++middle;
      count = static_cast<difference>(count - half - 1);
    } else if (detail::truth(less(value, *middle))) {
      count = half;
    } else {
      // One of them is found, and both ends are searched from here.
      const It begin = detail::find_lower(first, half, value, less);
      const auto behind = static_cast<difference>(count - half - 1);
      return pair<It, It>(begin,
                          detail::find_upper(++middle, behind, value, less));
    }
  }
  return pair<It, It>(first, first);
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

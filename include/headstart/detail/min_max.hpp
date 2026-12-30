#ifndef HEADSTART_DETAIL_MIN_MAX_HPP
#define HEADSTART_DETAIL_MIN_MAX_HPP

#include "initializer_list.hpp"
#include "predicates.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The smallest and the largest of a few values. Windows has macros called min
/// and max, so both names are in parentheses.

namespace headstart {
inline namespace HEADSTART_ABI {

// Only its name is needed here. <algorithm> has all of it.
template <class First, class Second> struct pair;

// The standard wants references, even to a temporary.
// NOLINTBEGIN(bugprone-return-const-ref-from-parameter)

/// The smaller one of two values, or the smallest one of a list. It is the
/// first of them when several are the smallest.
template <class T, class Compare, class... Never>
[[nodiscard]] constexpr const T &(min)(const T &a, const T &b, Compare less,
                                       detail::never<Never>...) {
  return detail::truth(less(b, a)) ? b : a;
}
template <class T, class... Never>
[[nodiscard]] constexpr const T &(min)(const T &a, const T &b,
                                       detail::never<Never>...) {
  return detail::truth(b < a) ? b : a;
}
template <class T, class Compare, class... Never>
[[nodiscard]] constexpr T(min)(std::initializer_list<T> list, Compare less,
                               detail::never<Never>...) {
  const T *smallest = list.begin();
  for (const T *it = smallest + 1; it != list.end(); ++it) {
    if (detail::truth(less(*it, *smallest))) {
      smallest = it;
    }
  }
  return *smallest;
}
template <class T, class... Never>
[[nodiscard]] constexpr T(min)(std::initializer_list<T> list,
                               detail::never<Never>...) {
  return (headstart::min)(list, detail::by_less());
}

/// The larger one of two values, or the largest one of a list. It is the first
/// of them when several are the largest.
template <class T, class Compare, class... Never>
[[nodiscard]] constexpr const T &(max)(const T &a, const T &b, Compare less,
                                       detail::never<Never>...) {
  return detail::truth(less(a, b)) ? b : a;
}
template <class T, class... Never>
[[nodiscard]] constexpr const T &(max)(const T &a, const T &b,
                                       detail::never<Never>...) {
  return detail::truth(a < b) ? b : a;
}
template <class T, class Compare, class... Never>
[[nodiscard]] constexpr T(max)(std::initializer_list<T> list, Compare less,
                               detail::never<Never>...) {
  const T *largest = list.begin();
  for (const T *it = largest + 1; it != list.end(); ++it) {
    if (detail::truth(less(*largest, *it))) {
      largest = it;
    }
  }
  return *largest;
}
template <class T, class... Never>
[[nodiscard]] constexpr T(max)(std::initializer_list<T> list,
                               detail::never<Never>...) {
  return (headstart::max)(list, detail::by_less());
}

namespace detail {
/// The first of the smallest elements and the last of the largest ones.
template <class It> struct extremes {
  It smallest;
  It largest;

  /// Takes two more elements into account, of which the second isn't less than
  /// the first.
  template <class Compare>
  constexpr void see(const It &small, const It &large, Compare &less) {
    if (detail::truth(less(*small, *smallest))) {
      smallest = small;
    }
    if (!detail::truth(less(*large, *largest))) {
      largest = large;
    }
  }
};
/// Looks at two elements at a time. Only the smaller one can be the smallest of
/// all, so this takes three comparisons for two elements.
template <class It, class S, class Compare>
constexpr extremes<It> find_extremes(It first, const S &last, Compare &less) {
  extremes<It> found = {first, first};
  if (first == last) {
    return found;
  }
  ++first;
  if (first == last) {
    return found;
  }
  (detail::truth(less(*first, *found.smallest)) ? found.smallest
                                                : found.largest) = first;
  for (++first; first != last; ++first) {
    It small = first;
    It large = first;
    It next = first;
    ++next;
    if (next != last) {
      (detail::truth(less(*next, *first)) ? small : large) = next;
      first = next;
    }
    found.see(small, large, less);
  }
  return found;
}
} // namespace detail

/// The smaller and the larger one of two values, in this order, or the smallest
/// and the largest one of a list.
template <class T, class Compare, class... Never>
[[nodiscard]] constexpr pair<const T &, const T &>
minmax(const T &a, const T &b, Compare less, detail::never<Never>...) {
  return detail::truth(less(b, a)) ? pair<const T &, const T &>(b, a)
                                   : pair<const T &, const T &>(a, b);
}
template <class T, class... Never>
[[nodiscard]] constexpr pair<const T &, const T &>
minmax(const T &a, const T &b, detail::never<Never>...) {
  return headstart::minmax(a, b, detail::by_less());
}
template <class T, class Compare, class... Never>
[[nodiscard]] constexpr pair<T, T>
minmax(std::initializer_list<T> list, Compare less, detail::never<Never>...) {
  const auto found = detail::find_extremes(list.begin(), list.end(), less);
  return pair<T, T>(*found.smallest, *found.largest);
}
template <class T, class... Never>
[[nodiscard]] constexpr pair<T, T> minmax(std::initializer_list<T> list,
                                          detail::never<Never>...) {
  return headstart::minmax(list, detail::by_less());
}

/// The value itself if it is between two others, else the nearer one of them.
template <class T, class Compare, class... Never>
[[nodiscard]] constexpr const T &clamp(const T &value, const T &low,
                                       const T &high, Compare less,
                                       detail::never<Never>...) {
  return detail::truth(less(value, low))    ? low
         : detail::truth(less(high, value)) ? high
                                            : value;
}
template <class T, class... Never>
[[nodiscard]] constexpr const T &clamp(const T &value, const T &low,
                                       const T &high, detail::never<Never>...) {
  return headstart::clamp(value, low, high, detail::by_less());
}
// NOLINTEND(bugprone-return-const-ref-from-parameter)

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

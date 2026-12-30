#ifndef HEADSTART_DETAIL_MIN_ELEMENT_HPP
#define HEADSTART_DETAIL_MIN_ELEMENT_HPP

#include "contiguous.hpp"
#include "min_max.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The places of the smallest and the largest element of a range.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
/// The first place that is better than all before it, and as good as all behind
/// it.
template <class It, class S, class Test>
constexpr It find_best(It first, const S &last, Test is_better) {
  It best = first;
  if (first == last) {
    return best;
  }
  while (++first != last) {
    if (is_better(first, best)) {
      best = first;
    }
  }
  return best;
}
} // namespace detail

/// The first one of the smallest elements, or the end of an empty range.
template <class It, class Compare, class... Never>
[[nodiscard]] constexpr It min_element(It first, It last, Compare less,
                                       detail::never<Never>...) {
  return detail::find_best(first, last, [&less](const It &a, const It &b) {
    return detail::truth(less(*a, *b));
  });
}
template <class It, class... Never>
[[nodiscard]] constexpr It min_element(It first, It last,
                                       detail::never<Never>...) {
  return headstart::min_element(first, last, detail::by_less());
}
/// The first one of the largest elements, or the end of an empty range.
template <class It, class Compare, class... Never>
[[nodiscard]] constexpr It max_element(It first, It last, Compare less,
                                       detail::never<Never>...) {
  return detail::find_best(first, last, [&less](const It &a, const It &b) {
    return detail::truth(less(*b, *a));
  });
}
template <class It, class... Never>
[[nodiscard]] constexpr It max_element(It first, It last,
                                       detail::never<Never>...) {
  return headstart::max_element(first, last, detail::by_less());
}
/// The first one of the smallest elements and the last one of the largest.
template <class It, class Compare, class... Never>
[[nodiscard]] constexpr pair<It, It>
minmax_element(It first, It last, Compare less, detail::never<Never>...) {
  const auto found = detail::find_extremes(first, last, less);
  return pair<It, It>(found.smallest, found.largest);
}
template <class It, class... Never>
[[nodiscard]] constexpr pair<It, It> minmax_element(It first, It last,
                                                    detail::never<Never>...) {
  return headstart::minmax_element(first, last, detail::by_less());
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

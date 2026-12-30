#ifndef HEADSTART_DETAIL_RANGE_BOUNDS_HPP
#define HEADSTART_DETAIL_RANGE_BOUNDS_HPP

#include "bounds.hpp"
#include "range_shapes.hpp"
#include "subrange.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Algorithms that look for a value in a range that is in order.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_algorithms {
/// Such an algorithm: (first, last, value) or (range, value), and then maybe a
/// comparison and a projection. Core gets the projection for the elements, and
/// one that leaves the value as it is.
template <class Core> struct with_value_in_order {
  template <
      forward_iterator It, sentinel_for<It> S, class By = identity,
      class T = projected_value_t<It, By>,
      indirect_strict_weak_order<const T *, projected<It, By>> F = ranges::less>
  [[nodiscard]] constexpr auto operator()(It first, S last, const T &value,
                                          F f = {}, By by = {}) const {
    identity same;
    return Core::run(first, last, value,
                     two_sided<F, By, identity>{f, by, same});
  }
  template <forward_range R, class By = identity,
            class T = projected_value_t<iterator_t<R>, By>,
            indirect_strict_weak_order<const T *, projected<iterator_t<R>, By>>
                F = ranges::less>
  [[nodiscard]] constexpr auto operator()(R &&r, const T &value, F f = {},
                                          By by = {}) const {
    return detail_algorithms::lend<R>((*this)(ranges::begin(r), ranges::end(r),
                                              value, static_cast<F &&>(f),
                                              static_cast<By &&>(by)));
  }
};
struct finds_lower {
  template <class It, class S, class T, class Calls>
  static constexpr It run(It first, S last, const T &value,
                          const Calls &calls) {
    const auto less = calls.forth();
    return detail::find_lower(first, ranges::distance(first, last), value,
                              less);
  }
};
struct finds_upper {
  template <class It, class S, class T, class Calls>
  static constexpr It run(It first, S last, const T &value,
                          const Calls &calls) {
    const auto less = calls.back();
    return detail::find_upper(first, ranges::distance(first, last), value,
                              less);
  }
};
struct finds_all_equal {
  template <class It, class S, class T, class Calls>
  static constexpr subrange<It> run(It first, S last, const T &value,
                                    const Calls &calls) {
    const auto less = calls.forth();
    const auto greater = calls.back();
    const auto both = detail::find_both(first, ranges::distance(first, last),
                                        value, less, greater);
    return {both.first, both.second};
  }
};
struct has_equal {
  template <class It, class S, class T, class Calls>
  static constexpr bool run(It first, S last, const T &value,
                            const Calls &calls) {
    const auto less = calls.back();
    const It found = finds_lower::run(first, last, value, calls);
    return found != last && !less(value, *found);
  }
};
} // namespace detail_algorithms

inline namespace functions {
/// The first element of a sorted range that isn't less than a value: the first
/// place where the value could be inserted.
inline constexpr detail_algorithms::with_value_in_order<
    detail_algorithms::finds_lower>
    lower_bound{};
/// The first element of a sorted range that is greater than a value: the last
/// place where the value could be inserted.
inline constexpr detail_algorithms::with_value_in_order<
    detail_algorithms::finds_upper>
    upper_bound{};
/// All elements of a sorted range that are neither less nor greater than a
/// value: from lower_bound() to upper_bound().
inline constexpr detail_algorithms::with_value_in_order<
    detail_algorithms::finds_all_equal>
    equal_range{};
/// Whether a sorted range has an element that is neither less nor greater than
/// a value.
inline constexpr detail_algorithms::with_value_in_order<
    detail_algorithms::has_equal>
    binary_search{};
} // namespace functions

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

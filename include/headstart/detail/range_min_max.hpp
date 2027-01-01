#ifndef HEADSTART_DETAIL_RANGE_MIN_MAX_HPP
#define HEADSTART_DETAIL_RANGE_MIN_MAX_HPP

#include "min_element.hpp"
#include "pair.hpp"
#include "range_shapes.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The smallest and the largest element of a range, of a list or of two values.
/// Windows has macros called min and max, so both names are in parentheses
/// where somebody calls them.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

// The standard wants references, even to a temporary.
// NOLINTBEGIN(bugprone-return-const-ref-from-parameter)
namespace detail_algorithms {

/// Where the first one of the largest elements is, or of the smallest.
template <bool Largest> struct finds_best : for_order {
  template <class It, class S, class Less>
  static constexpr It run(It first, const S &last, Less less) {
    return detail::find_best(first, last, [&less](const It &a, const It &b) {
      return Largest ? less(*b, *a) : less(*a, *b);
    });
  }
};
/// Where the first one of the smallest and the last one of the largest are.
struct finds_both : for_order {
  template <class It, class S, class Less>
  static constexpr min_max_result<It> run(It first, const S &last, Less less) {
    const auto found = detail::find_extremes(first, last, less);
    return {found.smallest, found.largest};
  }
};

/// Two values, a list or a range, and then maybe a function and a projection.
/// Core has a function for two values, and one for everything else that gives
/// values back and no places.
template <class Core> struct picker {
  template <
      class T, class By = identity,
      indirect_strict_weak_order<projected<const T *, By>> F = ranges::less>
  [[nodiscard]] constexpr decltype(auto)
  operator()(const T &a, const T &b, F f = {}, By by = {}) const {
    return Core::of_two(a, b, detail_algorithms::compose(f, by));
  }
  template <
      copyable T, class By = identity,
      indirect_strict_weak_order<projected<const T *, By>> F = ranges::less>
  [[nodiscard]] constexpr auto operator()(std::initializer_list<T> list,
                                          F f = {}, By by = {}) const {
    return Core::template of_range<T>(list.begin(), list.end(),
                                      detail_algorithms::compose(f, by));
  }
  template <
      input_range R, class By = identity,
      indirect_strict_weak_order<projected<iterator_t<R>, By>> F = ranges::less>
    requires indirectly_copyable_storable<iterator_t<R>, range_value_t<R> *>
  [[nodiscard]] constexpr auto operator()(R &&r, F f = {}, By by = {}) const {
    auto first = ranges::begin(r);
    const auto goal = detail_algorithms::end_of(first, ranges::end(r));
    return Core::template of_range<range_value_t<R>>(
        static_cast<iterator_t<R> &&>(first), goal,
        detail_algorithms::compose(f, by));
  }
};
/// Whether an algorithm keeps places while it goes on, and not values. Values
/// that a processor holds in a register are quicker, and what can be read only
/// once has no places.
template <class It, class T>
concept keeps_places = forward_iterator<It> && !detail::is_simple<T>;

template <bool Largest> struct picks_best {
  template <class T, class Less>
  static constexpr const T &of_two(const T &a, const T &b, Less less) {
    return (Largest ? less(a, b) : less(b, a)) ? b : a;
  }
  template <class T, class It, class S, class Less>
  static constexpr T of_range(It first, const S &last, Less less) {
    if constexpr (keeps_places<It, T>) {
      return T(*finds_best<Largest>::run(first, last, less));
    } else {
      T best(*first);
      ++first;
      picks_best::go_on(best, static_cast<It &&>(first), last, less);
      return best;
    }
  }
  template <class T, class It, class S, class Less>
  static constexpr void go_on(T &best, It first, const S &last, Less &less) {
    for (; first != last; ++first) {
      if (Largest ? less(best, *first) : less(*first, best)) {
        best = *first;
      }
    }
  }
};
struct picks_both {
  template <class T, class Less>
  static constexpr min_max_result<const T &> of_two(const T &a, const T &b,
                                                    Less less) {
    if (less(b, a)) {
      return {b, a};
    }
    return {a, b};
  }
  template <class T, class It, class S, class Less>
  static constexpr min_max_result<T> of_range(It first, const S &last,
                                              Less less) {
    if constexpr (keeps_places<It, T>) {
      const auto found = detail::find_extremes(first, last, less);
      T low(*found.smallest);
      if (found.smallest == found.largest) {
        // Its iterator may have moved the element away.
        return {T(low), static_cast<T &&>(low)};
      }
      return {static_cast<T &&>(low), T(*found.largest)};
    } else {
      T low(*first);
      T high(low);
      ++first;
      picks_both::go_on(low, high, static_cast<It &&>(first), last, less);
      return {static_cast<T &&>(low), static_cast<T &&>(high)};
    }
  }
  template <class T, class It, class S, class Less>
  static constexpr void go_on(T &low, T &high, It first, const S &last,
                              Less &less) {
    // Only the smaller one of two can be the smallest of all, so two of them
    // take three comparisons. For numbers a processor has a quicker way.
    constexpr bool takes_two = !detail::is_plain_less<Less, T>;
    while (first != last) {
      T small(*first);
      T large(small);
      ++first;
      bool has_second = takes_two && first != last;
      if (has_second) {
        T &place = less(*first, small) ? small : large;
        place = *first;
        ++first;
      }
      if (less(small, low)) {
        low = static_cast<T &&>(small);
      }
      if (!less(large, high)) {
        high = static_cast<T &&>(large);
      }
    }
  }
};

struct clamper {
  template <
      class T, class By = identity,
      indirect_strict_weak_order<projected<const T *, By>> F = ranges::less>
  [[nodiscard]] constexpr const T &operator()(const T &value, const T &low,
                                              const T &high, F f = {},
                                              By by = {}) const {
    // The standard allows only three calls of the projection. So the first
    // comparison borrows what the projection gave for the value, if it takes
    // anything borrowed, and leaves it for the second one.
    auto &&seen = detail::invoke(by, value);
    using view = decltype(seen);
    using loan = conditional_t<
        is_invocable_v<F &, view &, decltype(detail::invoke(by, low))>, view &,
        view>;
    if (detail::truth(detail::invoke(f, static_cast<loan>(seen),
                                     detail::invoke(by, low)))) {
      return low;
    }
    return detail::truth(detail::invoke(f, detail::invoke(by, high),
                                        static_cast<view>(seen)))
               ? high
               : value;
  }
};
} // namespace detail_algorithms
// NOLINTEND(bugprone-return-const-ref-from-parameter)

template <class T> using minmax_result = min_max_result<T>;
template <class It> using minmax_element_result = min_max_result<It>;

inline namespace functions {
/// The smallest value. It is the first of them when several are the smallest.
inline constexpr detail_algorithms::picker<detail_algorithms::picks_best<false>>
    min{};
/// The largest value. It is the first of them when several are the largest.
inline constexpr detail_algorithms::picker<detail_algorithms::picks_best<true>>
    max{};
/// The smallest and the largest value.
inline constexpr detail_algorithms::picker<detail_algorithms::picks_both>
    minmax{};
/// The first one of the smallest elements, or the end of an empty range.
inline constexpr detail_algorithms::with_order<
    detail_algorithms::finds_best<false>>
    min_element{};
/// The first one of the largest elements, or the end of an empty range.
inline constexpr detail_algorithms::with_order<
    detail_algorithms::finds_best<true>>
    max_element{};
/// The first one of the smallest elements and the last one of the largest.
inline constexpr detail_algorithms::with_order<detail_algorithms::finds_both>
    minmax_element{};
/// The value itself if it is between two others, else the nearer one of them.
inline constexpr detail_algorithms::clamper clamp{};
} // namespace functions

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

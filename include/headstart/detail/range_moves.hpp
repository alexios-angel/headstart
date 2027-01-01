#ifndef HEADSTART_DETAIL_RANGE_MOVES_HPP
#define HEADSTART_DETAIL_RANGE_MOVES_HPP

#include "neighbors.hpp"
#include "partition.hpp"
#include "range_places.hpp"
#include "remove.hpp"
#include "rotate.hpp"
#include "shift_elements.hpp"
#include "subrange.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Algorithms that move the elements of a range to one of its ends, and give
/// the part that begins there or that is left.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_algorithms {
/// Moves the elements that pass a test before the others: (first, last, test)
/// or (range, test), and then maybe a projection. Gives the others.
template <class Core> struct splitter {
  template <permutable It, sentinel_for<It> S, class By = identity,
            indirect_unary_predicate<projected<It, By>> Test>
    requires(Core::template fits<It>)
  constexpr subrange<It> operator()(It first, S last, Test test,
                                    By by = {}) const {
    const It goal = ranges::next(first, last);
    const auto border = Core::run(detail_algorithms::enter(first),
                                  detail_algorithms::enter(goal),
                                  detail_algorithms::ask<It>(test, by));
    return {detail_algorithms::leave(border), goal};
  }
  template <forward_range R, class By = identity,
            indirect_unary_predicate<projected<iterator_t<R>, By>> Test>
    requires permutable<iterator_t<R>> && (Core::template fits<iterator_t<R>>)
  constexpr borrowed_subrange_t<R> operator()(R &&r, Test test,
                                              By by = {}) const {
    return (*this)(ranges::begin(r), ranges::end(r), static_cast<Test &&>(test),
                   static_cast<By &&>(by));
  }
};
struct splits : for_forward {
  static constexpr auto run(auto first, auto last, auto passes) {
    return headstart::partition(first, last, passes);
  }
};
struct splits_stably {
  template <class It> static constexpr bool fits = bidirectional_iterator<It>;
  static constexpr auto run(auto first, auto last, auto passes) {
    return headstart::stable_partition(first, last, passes);
  }
};

/// Moves the elements to the front that don't pass a test. Gives the rest,
/// whose elements have no value that anybody knows.
struct removes {
  template <class It> static constexpr bool fits = permutable<It>;

  template <class It, class S, class Test>
  static constexpr subrange<It> run(It first, S last, Test test) {
    const It goal = ranges::next(first, last);
    const auto left = detail::keep_others(
        detail_algorithms::enter(first), detail_algorithms::enter(goal),
        [&test](const auto &it) {
          return test(*detail_algorithms::leave(it));
        });
    return {detail_algorithms::leave(left), goal};
  }
};
/// The same for the elements with a value.
struct removes_value : removes {
  template <class It, class S, class T, class By>
  static constexpr subrange<It> run(It first, S last, equals<T, By> test) {
    if constexpr (detail::is_simple<T>) {
      const T value = test.value; // It may be one of those that move.
      return removes::run(first, last, equals<T, By>{value, test.by});
    } else {
      return removes::run(first, last, test);
    }
  }
};

/// Leaves only the first of several elements in a row that are the same. Gives
/// the rest, whose elements have no value that anybody knows.
struct unifier {
  template <
      permutable It, sentinel_for<It> S, class By = identity,
      indirect_equivalence_relation<projected<It, By>> F = ranges::equal_to>
  [[nodiscard]] constexpr subrange<It> operator()(It first, S last, F f = {},
                                                  By by = {}) const {
    const It goal = ranges::next(first, last);
    const auto left = headstart::unique(detail_algorithms::enter(first),
                                        detail_algorithms::enter(goal),
                                        detail_algorithms::ask<It>(f, by));
    return {detail_algorithms::leave(left), goal};
  }
  template <forward_range R, class By = identity,
            indirect_equivalence_relation<projected<iterator_t<R>, By>> F =
                ranges::equal_to>
    requires permutable<iterator_t<R>>
  [[nodiscard]] constexpr borrowed_subrange_t<R> operator()(R &&r, F f = {},
                                                            By by = {}) const {
    return (*this)(ranges::begin(r), ranges::end(r), static_cast<F &&>(f),
                   static_cast<By &&>(by));
  }
};

/// Exchanges the two parts of a range. Gives the part that was the first one.
struct rotator {
  template <permutable It, sentinel_for<It> S>
  constexpr subrange<It> operator()(It first, It middle, S last) const {
    const It goal = ranges::next(middle, last);
    const auto border = headstart::rotate(detail_algorithms::enter(first),
                                          detail_algorithms::enter(middle),
                                          detail_algorithms::enter(goal));
    return {detail_algorithms::leave(border), goal};
  }
  template <forward_range R>
    requires permutable<iterator_t<R>>
  constexpr borrowed_subrange_t<R> operator()(R &&r,
                                              iterator_t<R> middle) const {
    return (*this)(ranges::begin(r), static_cast<iterator_t<R> &&>(middle),
                   ranges::end(r));
  }
};

/// Moves all elements this many places to one end. Gives those that are still
/// there.
template <bool ToFront> struct shifter {
  template <permutable It, sentinel_for<It> S>
  constexpr subrange<It> operator()(It first, S last,
                                    iter_difference_t<It> places) const {
    const It goal = ranges::next(first, last);
    const auto from = detail_algorithms::enter(first);
    const auto to = detail_algorithms::enter(goal);
    if constexpr (ToFront) {
      const auto left = headstart::shift_left(from, to, places);
      return {first, detail_algorithms::leave(left)};
    } else {
      const auto left = headstart::shift_right(from, to, places);
      return {detail_algorithms::leave(left), goal};
    }
  }
  template <forward_range R>
    requires permutable<iterator_t<R>>
  constexpr borrowed_subrange_t<R>
  operator()(R &&r, range_difference_t<R> places) const {
    return (*this)(ranges::begin(r), ranges::end(r), places);
  }
};
} // namespace detail_algorithms

inline namespace functions {
/// Moves the elements that pass a test before the others, which it gives back.
/// No side keeps its order.
inline constexpr detail_algorithms::splitter<detail_algorithms::splits>
    partition{};
/// Moves the elements that pass a test before the others, which it gives back.
/// Both keep their order.
inline constexpr detail_algorithms::splitter<detail_algorithms::splits_stably>
    stable_partition{};
/// Moves all elements but those with this value to the front. Gives the rest.
inline constexpr detail_algorithms::with_value<detail_algorithms::removes_value>
    remove{};
/// Moves all elements to the front that don't pass a test. Gives the rest.
inline constexpr detail_algorithms::with_test<detail_algorithms::removes>
    remove_if{};
/// Leaves only the first of several elements in a row that are the same. Gives
/// the rest.
inline constexpr detail_algorithms::unifier unique{};
/// Exchanges the two parts of a range, so that `middle` comes first. Gives the
/// part that was the first one.
inline constexpr detail_algorithms::rotator rotate{};
/// Moves all elements this many places to the front. Gives those that are still
/// there.
inline constexpr detail_algorithms::shifter<true> shift_left{};
/// Moves all elements this many places to the back. Gives those that are still
/// there.
inline constexpr detail_algorithms::shifter<false> shift_right{};
} // namespace functions

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

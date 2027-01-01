#ifndef HEADSTART_DETAIL_RANGE_SORT_HPP
#define HEADSTART_DETAIL_RANGE_SORT_HPP

#include "heap.hpp"
#include "merge.hpp"
#include "range_places.hpp"
#include "select.hpp"
#include "sort.hpp"
#include "stable_sort.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Algorithms that put a range in order, or in half an order.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_algorithms {
/// A range whose elements change places: (first, last) or (range), and then
/// maybe a comparison and a projection. Gives back the end.
template <class Core> struct sorter {
  template <random_access_iterator It, sentinel_for<It> S,
            class F = ranges::less, class By = identity>
    requires sortable<It, F, By>
  constexpr It operator()(It first, S last, F f = {}, By by = {}) const {
    const It goal = ranges::next(first, last);
    Core::run(detail_algorithms::enter(first), detail_algorithms::enter(goal),
              detail_algorithms::ask_order<It>(f, by));
    return goal;
  }
  template <random_access_range R, class F = ranges::less, class By = identity>
    requires sortable<iterator_t<R>, F, By>
  constexpr borrowed_iterator_t<R> operator()(R &&r, F f = {},
                                              By by = {}) const {
    return (*this)(ranges::begin(r), ranges::end(r), static_cast<F &&>(f),
                   static_cast<By &&>(by));
  }
};
struct sorts {
  static constexpr void run(auto first, auto last, auto less) {
    headstart::sort(first, last, less);
  }
};
struct sorts_stably {
  static constexpr void run(auto first, auto last, auto less) {
    headstart::stable_sort(first, last, less);
  }
};
struct makes_heap {
  static constexpr void run(auto first, auto last, auto less) {
    headstart::make_heap(first, last, less);
  }
};
struct pushes_heap {
  static constexpr void run(auto first, auto last, auto less) {
    headstart::push_heap(first, last, less);
  }
};
struct pops_heap {
  static constexpr void run(auto first, auto last, auto less) {
    headstart::pop_heap(first, last, less);
  }
};
struct sorts_heap {
  static constexpr void run(auto first, auto last, auto less) {
    headstart::sort_heap(first, last, less);
  }
};

/// The same with a place in between: (first, middle, last) or (range, middle).
template <class Core> struct sorter_with_middle {
  template <bidirectional_iterator It, sentinel_for<It> S,
            class F = ranges::less, class By = identity>
    requires(Core::template fits<It>) && sortable<It, F, By>
  constexpr It operator()(It first, It middle, S last, F f = {},
                          By by = {}) const {
    const It goal = ranges::next(middle, last);
    Core::run(detail_algorithms::enter(first), detail_algorithms::enter(middle),
              detail_algorithms::enter(goal),
              detail_algorithms::ask_order<It>(f, by));
    return goal;
  }
  template <bidirectional_range R, class F = ranges::less, class By = identity>
    requires(Core::template fits<iterator_t<R>>) &&
            sortable<iterator_t<R>, F, By>
  constexpr borrowed_iterator_t<R> operator()(R &&r, iterator_t<R> middle,
                                              F f = {}, By by = {}) const {
    return (*this)(ranges::begin(r), static_cast<iterator_t<R> &&>(middle),
                   ranges::end(r), static_cast<F &&>(f),
                   static_cast<By &&>(by));
  }
};
struct for_jumps {
  template <class It> static constexpr bool fits = random_access_iterator<It>;
};
struct sorts_front : for_jumps {
  static constexpr void run(auto first, auto middle, auto last, auto less) {
    headstart::partial_sort(first, middle, last, less);
  }
};
struct places_one : for_jumps {
  static constexpr void run(auto first, auto nth, auto last, auto less) {
    headstart::nth_element(first, nth, last, less);
  }
};
struct merges_in_place : for_input {
  static constexpr void run(auto first, auto middle, auto last, auto less) {
    headstart::inplace_merge(first, middle, last, less);
  }
};

/// Copies the smallest elements in order, as many as there is room for.
struct sorting_copier {
  template <input_iterator It, sentinel_for<It> S, random_access_iterator Out,
            sentinel_for<Out> End, class F = ranges::less, class ByA = identity,
            class ByB = identity>
    requires indirectly_copyable<It, Out> && sortable<Out, F, ByB> &&
             orders_both<F, It, Out, ByA, ByB>
  constexpr in_out_result<It, Out>
  // NOLINTNEXTLINE(readability-function-size): std has as many parameters.
  operator()(It first, S last, Out to, End to_last, F f = {}, ByA by_a = {},
             ByB by_b = {}) const {
    const auto forth = two_sided<F, ByA, ByB>{f, by_a, by_b}.forth();
    const auto border = detail::copy_smallest(
        first, last, detail_algorithms::enter(to),
        detail_algorithms::enter(ranges::next(to, to_last)),
        [&forth](auto &&x, auto &&copy) {
          return forth(static_cast<decltype(x) &&>(x),
                       asks<Out, F, ByB>::look(copy));
        },
        detail_algorithms::ask_order<Out>(f, by_b));
    ranges::advance(first, last); // Without any room nobody has read them.
    return {static_cast<It &&>(first), detail_algorithms::leave(border)};
  }
  template <input_range R, random_access_range Out, class F = ranges::less,
            class ByA = identity, class ByB = identity>
    requires indirectly_copyable<iterator_t<R>, iterator_t<Out>> &&
             sortable<iterator_t<Out>, F, ByB> &&
             orders_both<F, iterator_t<R>, iterator_t<Out>, ByA, ByB>
  constexpr in_out_result<borrowed_iterator_t<R>, borrowed_iterator_t<Out>>
  operator()(R &&r, Out &&to, F f = {}, ByA by_a = {}, ByB by_b = {}) const {
    return (*this)(ranges::begin(r), ranges::end(r), ranges::begin(to),
                   ranges::end(to), static_cast<F &&>(f),
                   static_cast<ByA &&>(by_a), static_cast<ByB &&>(by_b));
  }
};
} // namespace detail_algorithms

template <class It, class Out>
using partial_sort_copy_result = in_out_result<It, Out>;

inline namespace functions {
/// Puts a range in order. Equal elements may change places.
inline constexpr detail_algorithms::sorter<detail_algorithms::sorts> sort{};
/// Puts a range in order. Equal elements stay in theirs.
inline constexpr detail_algorithms::sorter<detail_algorithms::sorts_stably>
    stable_sort{};
/// Makes a heap of a range.
inline constexpr detail_algorithms::sorter<detail_algorithms::makes_heap>
    make_heap{};
/// Adds the last element to the heap that all before it are.
inline constexpr detail_algorithms::sorter<detail_algorithms::pushes_heap>
    push_heap{};
/// Moves the largest element of a heap to the end. All before it are a heap
/// again.
inline constexpr detail_algorithms::sorter<detail_algorithms::pops_heap>
    pop_heap{};
/// Puts a heap in order.
inline constexpr detail_algorithms::sorter<detail_algorithms::sorts_heap>
    sort_heap{};
/// Moves the smallest elements to the part before `middle` and puts them in
/// order. The others follow in any order.
inline constexpr detail_algorithms::sorter_with_middle<
    detail_algorithms::sorts_front>
    partial_sort{};
/// Moves the element to `nth` that would be there if all were in order. None
/// before it is greater, and none behind it is less.
inline constexpr detail_algorithms::sorter_with_middle<
    detail_algorithms::places_one>
    nth_element{};
/// Makes one sorted range of the two before and behind `middle`. Of equal
/// elements, those of the first one come first.
inline constexpr detail_algorithms::sorter_with_middle<
    detail_algorithms::merges_in_place>
    inplace_merge{};
/// Copies the smallest elements in order, as many as there is room for.
inline constexpr detail_algorithms::sorting_copier partial_sort_copy{};
} // namespace functions

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

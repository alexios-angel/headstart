#ifndef HEADSTART_DETAIL_RANGE_SEARCH_HPP
#define HEADSTART_DETAIL_RANGE_SEARCH_HPP

#include "bounds.hpp"
#include "counting.hpp"
#include "neighbors.hpp"
#include "range_shapes.hpp"
#include "search.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Algorithms for ranges that look for elements and count them.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_algorithms {

/// The first element for which a test gives this answer, or the end.
template <bool Answer> struct finds_first : for_input {
  template <class It, class S, class Test>
  static constexpr It run(It first, const S &last, Test test) {
    return detail::find_answer<Answer>(static_cast<It &&>(first), last, test);
  }
  template <class It, class T>
  static constexpr It run(It first, const It &last, equals<T, identity> test) {
    return headstart::find(first, last, test.value);
  }
};
/// Whether there is such an element. The result is true if that is `Expected`.
template <bool Answer, bool Expected> struct has_answer : for_input {
  template <class It, class S, class Test>
  static constexpr bool run(It first, const S &last, Test test) {
    return detail::gives_answer<Answer>(static_cast<It &&>(first), last,
                                        test) == Expected;
  }
};
/// Whether an element is found.
struct finds_any : for_input {
  template <class It, class S, class Test>
  static constexpr bool run(It first, const S &last, Test test) {
    return finds_first<true>::run(static_cast<It &&>(first), last, test) !=
           last;
  }
};
/// How many elements pass a test.
struct counts : for_input {
  template <class It, class S, class Test>
  static constexpr iter_difference_t<It> run(It first, const S &last,
                                             Test test) {
    iter_difference_t<It> found = 0;
    for (; first != last; ++first) {
      if (test(*first)) {
        ++found;
      }
    }
    return found;
  }
};
/// Whether all that pass come before the others.
struct checks_partition : for_input {
  template <class It, class S, class Test>
  static constexpr bool run(It first, const S &last, Test test) {
    first = detail::find_answer<false>(static_cast<It &&>(first), last, test);
    if (first == last) {
      return true;
    }
    ++first;
    return has_answer<true, false>::run(static_cast<It &&>(first), last, test);
  }
};
/// The first of the others, if it is so.
struct finds_partition : for_forward {
  template <class It, class S, class Test>
  static constexpr It run(It first, const S &last, Test test) {
    return detail::find_border(first, ranges::distance(first, last),
                               [&test](const It &it) { return test(*it); });
  }
};
/// The first element that forms a pair with the next one.
struct finds_neighbors {
  using standard = ranges::equal_to;
  template <class It, class F, class By>
  static constexpr bool fits = indirectly_comparable<It, It, F, By, By>;
  template <class It, class S, class Same>
  static constexpr It run(It first, const S &last, Same same) {
    return detail::find_pair(first, last, [&same](const It &a, const It &b) {
      return same(*a, *b);
    });
  }
};
/// The first element that is the same as one of the other range.
struct finds_one_of : for_two {
  template <class A, class B, class F, class ByA, class ByB>
  static constexpr bool fits =
      forward_iterator<B> && indirectly_comparable<A, B, F, ByA, ByB>;
  template <class A, class AEnd, class B, class BEnd, class Calls>
  static constexpr A run(A a, const AEnd &a_end, B b, const BEnd &b_end,
                         const Calls &calls) {
    const auto same = calls.forth();
    for (; a != a_end; ++a) {
      const auto is_like_a = [&](auto &&x) {
        return same(*a, static_cast<decltype(x)>(x));
      };
      if (detail::find_answer<true>(b, b_end, is_like_a) != b_end) {
        break;
      }
    }
    return a;
  }
};
/// Whether the other range is a part of this one.
struct has_part : for_two {
  template <class A, class B, class F, class ByA, class ByB>
  static constexpr bool fits = forward_iterator<A> && forward_iterator<B> &&
                               indirectly_comparable<A, B, F, ByA, ByB>;
  template <class A, class AEnd, class B, class BEnd, class Calls>
  static constexpr bool run(A a, const AEnd &a_end, B b, const BEnd &b_end,
                            const Calls &calls) {
    auto same = calls.forth();
    if (b == b_end) {
      return true;
    }
    if constexpr (same_as<A, AEnd> && same_as<B, BEnd>) {
      return headstart::search(a, a_end, b, b_end, same) != a_end;
    } else {
      const auto part = detail::find_word(a, a_end, b, b_end, same);
      return part.first != part.last;
    }
  }
};

/// Calls a function with what a projection makes of each element.
struct visitor {
  template <input_iterator It, sentinel_for<It> S, class By = identity,
            indirectly_unary_invocable<projected<It, By>> F>
  constexpr in_fun_result<It, F> operator()(It first, S last, F f,
                                            By by = {}) const {
    for (; first != last; ++first) {
      detail::invoke(f, detail::invoke(by, *first));
    }
    return {static_cast<It &&>(first), static_cast<F &&>(f)};
  }
  template <input_range R, class By = identity,
            indirectly_unary_invocable<projected<iterator_t<R>, By>> F>
  constexpr in_fun_result<borrowed_iterator_t<R>, F>
  operator()(R &&r, F f, By by = {}) const {
    return (*this)(ranges::begin(r), ranges::end(r), static_cast<F &&>(f),
                   static_cast<By &&>(by));
  }
};
struct visitor_of_some {
  template <input_iterator It, class By = identity,
            indirectly_unary_invocable<projected<It, By>> F>
  constexpr in_fun_result<It, F> operator()(It first, iter_difference_t<It> n,
                                            F f, By by = {}) const {
    for (; n > 0; --n) {
      detail::invoke(f, detail::invoke(by, *first));
      ++first;
    }
    return {static_cast<It &&>(first), static_cast<F &&>(f)};
  }
};
} // namespace detail_algorithms

template <class It, class F> using for_each_result = in_fun_result<It, F>;
template <class It, class F> using for_each_n_result = in_fun_result<It, F>;

inline namespace functions {
/// Whether every element passes a test. With no elements it is true.
inline constexpr detail_algorithms::with_test<
    detail_algorithms::has_answer<false, false>>
    all_of{};
/// Whether at least one element passes a test.
inline constexpr detail_algorithms::with_test<
    detail_algorithms::has_answer<true, true>>
    any_of{};
/// Whether no element passes a test. With no elements it is true.
inline constexpr detail_algorithms::with_test<
    detail_algorithms::has_answer<true, false>>
    none_of{};
/// Whether an element has this value.
inline constexpr detail_algorithms::with_value<detail_algorithms::finds_any>
    contains{};
/// The first element with this value, or the end.
inline constexpr detail_algorithms::with_value<
    detail_algorithms::finds_first<true>>
    find{};
/// The first element that passes a test, or the end.
inline constexpr detail_algorithms::with_test<
    detail_algorithms::finds_first<true>>
    find_if{};
/// The first element that doesn't pass a test, or the end.
inline constexpr detail_algorithms::with_test<
    detail_algorithms::finds_first<false>>
    find_if_not{};
/// How many elements have this value.
inline constexpr detail_algorithms::with_value<detail_algorithms::counts>
    count{};
/// How many elements pass a test.
inline constexpr detail_algorithms::with_test<detail_algorithms::counts>
    count_if{};
/// Whether all elements that pass a test come before the others.
inline constexpr detail_algorithms::with_test<
    detail_algorithms::checks_partition>
    is_partitioned{};
/// The first element of such a range that doesn't pass, or the end. Each
/// question halves what is left.
inline constexpr detail_algorithms::with_test<
    detail_algorithms::finds_partition>
    partition_point{};
/// The first element that is the same as the next one, or the end. Another test
/// may say what the same is.
inline constexpr detail_algorithms::with_order<
    detail_algorithms::finds_neighbors>
    adjacent_find{};
/// The first element that is the same as one of another range, or the end.
inline constexpr detail_algorithms::with_two<detail_algorithms::finds_one_of>
    find_first_of{};
/// Whether a range has another one in it. Nothing is in all of them.
inline constexpr detail_algorithms::with_two<detail_algorithms::has_part>
    contains_subrange{};
/// Calls a function with each element, from the first to the last. Gives back
/// the function, too, because it may have counted something.
inline constexpr detail_algorithms::visitor for_each{};
/// The same for this many elements.
inline constexpr detail_algorithms::visitor_of_some for_each_n{};
} // namespace functions

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

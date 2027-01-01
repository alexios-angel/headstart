#ifndef HEADSTART_DETAIL_RANGE_COMPARE_HPP
#define HEADSTART_DETAIL_RANGE_COMPARE_HPP

#include "equal.hpp"
#include "heap.hpp"
#include "neighbors.hpp"
#include "pair.hpp"
#include "permutations.hpp"
#include "range_shapes.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Algorithms for ranges that compare two of them, or the elements of one with
/// each other.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_algorithms {

/// Whether the classic algorithm for two ranges can do the work, because both
/// ends are iterators.
template <class A, class AEnd, class B, class BEnd>
concept is_classic = same_as<A, AEnd> && same_as<B, BEnd>;
/// Whether two ranges are known to have different lengths without a walk.
template <class A, class AEnd, class B, class BEnd>
constexpr bool differ_in_length(const A &a, const AEnd &a_end, const B &b,
                                const BEnd &b_end) {
  if constexpr (sized_sentinel_for<AEnd, A> && sized_sentinel_for<BEnd, B>) {
    return a_end - a != b_end - b;
  } else {
    return false;
  }
}

/// Where two ranges differ for the first time.
struct finds_difference : for_two {
  template <class A, class AEnd, class B, class BEnd, class Calls>
  static constexpr in_in_result<A, B>
  run(A a, const AEnd &a_end, B b, const BEnd &b_end, const Calls &calls) {
    const auto same = calls.forth();
    if constexpr (is_classic<A, AEnd, B, BEnd> &&
                  is_same_v<decltype(same), const detail::by_equality>) {
      const auto found = headstart::mismatch(a, a_end, b, b_end);
      return {found.first, found.second};
    } else {
      while (a != a_end && b != b_end && same(*a, *b)) {
        ++a;
        ++b;
      }
      return {static_cast<A &&>(a), static_cast<B &&>(b)};
    }
  }
};
/// Whether two ranges have the same elements.
struct checks_equality : for_two {
  static constexpr bool wants_same_length = true;
  template <class A, class AEnd, class B, class BEnd, class Calls>
  static constexpr bool run(A a, const AEnd &a_end, B b, const BEnd &b_end,
                            const Calls &calls) {
    const auto same = calls.forth();
    if constexpr (is_classic<A, AEnd, B, BEnd> &&
                  is_same_v<decltype(same), const detail::by_equality>) {
      return headstart::equal(a, a_end, b, b_end);
    } else if (detail_algorithms::differ_in_length(a, a_end, b, b_end)) {
      return false;
    } else {
      const auto [a_left, b_left] = finds_difference::run(
          static_cast<A &&>(a), a_end, static_cast<B &&>(b), b_end, calls);
      return a_left == a_end && b_left == b_end;
    }
  }
};
/// Whether the first range begins with the second one.
struct checks_beginning : for_two {
  template <class A, class AEnd, class B, class BEnd, class Calls>
  static constexpr bool run(A a, const AEnd &a_end, B b, const BEnd &b_end,
                            const Calls &calls) {
    return finds_difference::run(static_cast<A &&>(a), a_end,
                                 static_cast<B &&>(b), b_end, calls)
               .in2 == b_end;
  }
};
/// Whether two ranges have the same elements in any order.
struct checks_shuffle : for_two {
  static constexpr bool wants_same_length = true;
  template <class A, class B, class F, class ByA, class ByB>
  static constexpr bool fits =
      forward_iterator<A> && forward_iterator<B> && requires {
        requires indirect_equivalence_relation<F, projected<A, ByA>,
                                               projected<B, ByB>>;
      };
  template <class A, class AEnd, class B, class BEnd, class Calls>
  static constexpr bool run(A a, const AEnd &a_end, B b, const BEnd &b_end,
                            const Calls &calls) {
    if (detail_algorithms::differ_in_length(a, a_end, b, b_end)) {
      return false;
    }
    // What is the same at the front needs no counting.
    const auto left = finds_difference::run(a, a_end, b, b_end, calls);
    if (left.in1 == a_end || left.in2 == b_end) {
      return left.in1 == a_end && left.in2 == b_end;
    }
    if constexpr (!sized_sentinel_for<AEnd, A> ||
                  !sized_sentinel_for<BEnd, B>) {
      if (ranges::distance(left.in1, a_end) !=
          ranges::distance(left.in2, b_end)) {
        return false;
      }
    }
    const auto same = calls.inside();
    const auto same_there = calls.forth();
    return detail::is_shuffled(left.in1, a_end, left.in2, b_end, same,
                               same_there);
  }
};
/// Whether the first range comes before the second one in a dictionary.
struct comes_before : for_two_in_order {
  template <class A, class AEnd, class B, class BEnd, class Calls>
  static constexpr bool run(A a, const AEnd &a_end, B b, const BEnd &b_end,
                            const Calls &calls) {
    const auto less = calls.forth();
    if constexpr (is_classic<A, AEnd, B, BEnd> &&
                  is_same_v<decltype(less), const detail::by_less>) {
      return headstart::lexicographical_compare(a, a_end, b, b_end);
    } else {
      return comes_before::step_by_step(static_cast<A &&>(a), a_end,
                                        static_cast<B &&>(b), b_end, less,
                                        calls.back());
    }
  }
  template <class A, class AEnd, class B, class BEnd, class Less, class Turned>
  static constexpr bool step_by_step(A a, const AEnd &a_end, B b,
                                     const BEnd &b_end, const Less &less,
                                     const Turned &turned) {
    for (; a != a_end && b != b_end; ++a) {
      if (less(*a, *b)) {
        return true;
      }
      if (turned(*b, *a)) {
        return false;
      }
      ++b;
    }
    return a == a_end && b != b_end;
  }
};
/// Whether a sorted range has all elements of another one.
struct has_all : for_two_in_order {
  template <class A, class AEnd, class B, class BEnd, class Calls>
  static constexpr bool run(A a, const AEnd &a_end, B b, const BEnd &b_end,
                            const Calls &calls) {
    const auto less = calls.forth();
    const auto turned = calls.back();
    for (; b != b_end; ++a) {
      if (a == a_end || turned(*b, *a)) {
        return false;
      }
      if (!less(*a, *b)) {
        ++b;
      }
    }
    return true;
  }
};

/// Whether the first range ends with the second one. Its class is one of its
/// own because a range may know its size when its ends don't tell it.
struct end_checker {
  /// `more` says how much longer the first range is.
  template <class A, class AEnd, class More, class B, class BEnd, class Calls>
  static constexpr bool run(A a, const AEnd &a_end, const More more, B b,
                            const BEnd &b_end, const Calls &calls) {
    ranges::advance(a, static_cast<iter_difference_t<A>>(more));
    return checks_beginning::run(static_cast<A &&>(a), a_end,
                                 static_cast<B &&>(b), b_end, calls);
  }
  template <input_iterator A, sentinel_for<A> AEnd, input_iterator B,
            sentinel_for<B> BEnd, class F = ranges::equal_to,
            class ByA = identity, class ByB = identity>
    requires(forward_iterator<A> || sized_sentinel_for<AEnd, A>) &&
            (forward_iterator<B> || sized_sentinel_for<BEnd, B>) &&
            indirectly_comparable<A, B, F, ByA, ByB>
  // NOLINTNEXTLINE(readability-function-size): std has as many parameters.
  [[nodiscard]] constexpr bool operator()(A a, AEnd a_last, B b, BEnd b_last,
                                          F f = {}, ByA by_a = {},
                                          ByB by_b = {}) const {
    const auto a_end = detail_algorithms::end_of(a, a_last);
    const auto b_end = detail_algorithms::end_of(b, b_last);
    const auto all = detail::as_length(ranges::distance(a, a_end));
    const auto wanted = detail::as_length(ranges::distance(b, b_end));
    return wanted <= all &&
           run(static_cast<A &&>(a), a_end, all - wanted, static_cast<B &&>(b),
               b_end, two_sided<F, ByA, ByB>{f, by_a, by_b});
  }
  template <input_range A, input_range B, class F = ranges::equal_to,
            class ByA = identity, class ByB = identity>
    requires(forward_range<A> || sized_range<A>) &&
            (forward_range<B> || sized_range<B>) &&
            indirectly_comparable<iterator_t<A>, iterator_t<B>, F, ByA, ByB>
  [[nodiscard]] constexpr bool operator()(A &&a, B &&b, F f = {}, ByA by_a = {},
                                          ByB by_b = {}) const {
    const auto all = detail::as_length(ranges::distance(a));
    const auto wanted = detail::as_length(ranges::distance(b));
    return wanted <= all &&
           run(ranges::begin(a), ranges::end(a), all - wanted, ranges::begin(b),
               ranges::end(b), two_sided<F, ByA, ByB>{f, by_a, by_b});
  }
};

/// The first element that is less than the one before it, or the end.
struct finds_disorder : for_order {
  template <class It, class S, class Less>
  static constexpr It run(It first, const S &last, Less less) {
    first = detail::last_in_order(first, last, less);
    return first == last ? first : ++first;
  }
};
/// Whether there is none.
struct checks_order : for_order {
  template <class It, class S, class Less>
  static constexpr bool run(It first, const S &last, Less less) {
    return detail::is_in_order(first, last, less);
  }
};
/// The first element that is greater than the one above it, or the end.
struct finds_heap_end : for_order {
  template <class It, class F, class By>
  static constexpr bool fits = random_access_iterator<It> && orders<F, It, By>;
  template <class It, class S, class Less>
  static constexpr It run(It first, const S &last, Less less) {
    return headstart::is_heap_until(first, ranges::next(first, last), less);
  }
};
/// Whether there is none.
struct checks_heap : finds_heap_end {
  template <class It, class S, class Less>
  static constexpr bool run(It first, const S &last, Less less) {
    return finds_heap_end::run(first, last, less) == last;
  }
};
} // namespace detail_algorithms

template <class A, class B> using mismatch_result = in_in_result<A, B>;

inline namespace functions {
/// The first place where two ranges differ, or where one of them ends.
inline constexpr detail_algorithms::with_two<
    detail_algorithms::finds_difference>
    mismatch{};
/// Whether two ranges have the same elements.
inline constexpr detail_algorithms::with_two<detail_algorithms::checks_equality>
    equal{};
/// Whether a range begins with another one.
inline constexpr detail_algorithms::with_two<
    detail_algorithms::checks_beginning>
    starts_with{};
/// Whether a range ends with another one.
inline constexpr detail_algorithms::end_checker ends_with{};
/// Whether two ranges have the same elements, in any order.
inline constexpr detail_algorithms::with_two<detail_algorithms::checks_shuffle>
    is_permutation{};
/// Whether the first range comes before the second one in a dictionary: at the
/// first difference it has the smaller element, or it ends there.
inline constexpr detail_algorithms::with_two<detail_algorithms::comes_before>
    lexicographical_compare{};
/// Whether a sorted range has all elements of another one.
inline constexpr detail_algorithms::with_two<detail_algorithms::has_all>
    includes{};
/// The first element that is less than the one before it, or the end. All
/// before it are in order.
inline constexpr detail_algorithms::with_order<
    detail_algorithms::finds_disorder>
    is_sorted_until{};
/// Whether no element is less than the one before it.
inline constexpr detail_algorithms::with_order<detail_algorithms::checks_order>
    is_sorted{};
/// The first element that is greater than the one above it, or the end. All
/// before it are a heap.
inline constexpr detail_algorithms::with_order<
    detail_algorithms::finds_heap_end>
    is_heap_until{};
/// Whether a range is a heap.
inline constexpr detail_algorithms::with_order<detail_algorithms::checks_heap>
    is_heap{};
} // namespace functions

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

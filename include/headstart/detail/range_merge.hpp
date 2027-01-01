#ifndef HEADSTART_DETAIL_RANGE_MERGE_HPP
#define HEADSTART_DETAIL_RANGE_MERGE_HPP

#include "range_copy.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Algorithms that make one sorted range of two: both of them together, or what
/// is in both, in one of them, or in only one.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_algorithms {
/// Two sorted ranges and a place to write to: (first, last, other, other_last,
/// to) or (range, other, to), and then maybe a comparison and two projections.
/// Core::run() moves the three iterators on.
template <class Core> struct joiner {
  template <class A, class B, class Out>
  using result = conditional_t<Core::reads_both, in_in_out_result<A, B, Out>,
                               in_out_result<A, Out>>;

  template <input_iterator A, sentinel_for<A> AEnd, input_iterator B,
            sentinel_for<B> BEnd, weakly_incrementable Out,
            class F = ranges::less, class ByA = identity, class ByB = identity>
    requires mergeable<A, B, Out, F, ByA, ByB>
  // NOLINTNEXTLINE(readability-function-size): std has as many parameters.
  constexpr result<A, B, Out> operator()(A a, AEnd a_last, B b, BEnd b_last,
                                         Out to, F f = {}, ByA by_a = {},
                                         ByB by_b = {}) const {
    Core::run(a, a_last, b, b_last, to, two_sided<F, ByA, ByB>{f, by_a, by_b});
    if constexpr (Core::reads_both) {
      return {
          static_cast<A &&>(a),
          static_cast<B &&>(b),
          static_cast<Out &&>(to),
      };
    } else {
      return {static_cast<A &&>(a), static_cast<Out &&>(to)};
    }
  }
  template <input_range A, input_range B, weakly_incrementable Out,
            class F = ranges::less, class ByA = identity, class ByB = identity>
    requires mergeable<iterator_t<A>, iterator_t<B>, Out, F, ByA, ByB>
  constexpr result<borrowed_iterator_t<A>, borrowed_iterator_t<B>, Out>
  operator()(A &&a, B &&b, Out to, F f = {}, ByA by_a = {},
             ByB by_b = {}) const {
    return (*this)(ranges::begin(a), ranges::end(a), ranges::begin(b),
                   ranges::end(b), static_cast<Out &&>(to),
                   static_cast<F &&>(f), static_cast<ByA &&>(by_a),
                   static_cast<ByB &&>(by_b));
  }
};

/// Goes on to the next element, and copies this one if somebody wants it.
template <bool IsWanted, class It, class Out>
constexpr void pass(It &it, Out &to) {
  if constexpr (IsWanted) {
    *to = *it;
    ++to;
  }
  ++it;
}
/// The same for all elements that are left.
template <bool IsWanted, class It, class S, class Out>
constexpr void pass_all(It &it, const S &last, Out &to) {
  if constexpr (IsWanted) {
    auto both =
        copies::run(static_cast<It &&>(it), last, static_cast<Out &&>(to));
    it = static_cast<It &&>(both.in);
    to = static_cast<Out &&>(both.out);
  } else {
    ranges::advance(it, last);
  }
}

/// All elements of two ranges in one order. Of equal ones, those of the first
/// range come first.
struct merges {
  static constexpr bool reads_both = true;
  template <class A, class AEnd, class B, class BEnd, class Out, class Calls>
  static constexpr void run(A &a, const AEnd &a_end, B &b, const BEnd &b_end,
                            Out &to, const Calls &calls) {
    const auto less = calls.back();
    while (a != a_end && b != b_end) {
      if (less(*b, *a)) {
        detail_algorithms::pass<true>(b, to);
      } else {
        detail_algorithms::pass<true>(a, to);
      }
    }
    detail_algorithms::pass_all<true>(a, a_end, to);
    detail_algorithms::pass_all<true>(b, b_end, to);
  }
};
/// Two ranges as sets: the elements that only the first one has, those that
/// only the second one has, and those of the first one that both have.
template <bool OnlyFirst, bool OnlySecond, bool Both> struct sifts {
  static constexpr bool reads_both = !OnlyFirst || OnlySecond;
  template <class A, class AEnd, class B, class BEnd, class Out, class Calls>
  static constexpr void run(A &a, const AEnd &a_end, B &b, const BEnd &b_end,
                            Out &to, const Calls &calls) {
    const auto less = calls.forth();
    const auto turned = calls.back();
    while (a != a_end && b != b_end) {
      if (less(*a, *b)) {
        detail_algorithms::pass<OnlyFirst>(a, to);
      } else if (turned(*b, *a)) {
        detail_algorithms::pass<OnlySecond>(b, to);
      } else {
        detail_algorithms::pass<Both>(a, to);
        ++b;
      }
    }
    detail_algorithms::pass_all<OnlyFirst>(a, a_end, to);
    if constexpr (reads_both) {
      detail_algorithms::pass_all<OnlySecond>(b, b_end, to);
    }
  }
};
} // namespace detail_algorithms

template <class A, class B, class Out>
using merge_result = in_in_out_result<A, B, Out>;
template <class A, class B, class Out>
using set_union_result = in_in_out_result<A, B, Out>;
template <class A, class B, class Out>
using set_intersection_result = in_in_out_result<A, B, Out>;
template <class A, class Out>
using set_difference_result = in_out_result<A, Out>;
template <class A, class B, class Out>
using set_symmetric_difference_result = in_in_out_result<A, B, Out>;

inline namespace functions {
/// Makes one sorted range of two. Of equal elements, those of the first range
/// come first.
inline constexpr detail_algorithms::joiner<detail_algorithms::merges> merge{};
/// Copies what is in one of two sorted ranges or in both. An element that is in
/// both comes from the first one.
inline constexpr detail_algorithms::joiner<
    detail_algorithms::sifts<true, true, true>>
    set_union{};
/// Copies from the first of two sorted ranges what is in both.
inline constexpr detail_algorithms::joiner<
    detail_algorithms::sifts<false, false, true>>
    set_intersection{};
/// Copies what is in the first of two sorted ranges, but not in the second.
inline constexpr detail_algorithms::joiner<
    detail_algorithms::sifts<true, false, false>>
    set_difference{};
/// Copies what is in only one of two sorted ranges.
inline constexpr detail_algorithms::joiner<
    detail_algorithms::sifts<true, true, false>>
    set_symmetric_difference{};
} // namespace functions

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

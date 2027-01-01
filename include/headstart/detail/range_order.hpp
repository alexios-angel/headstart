#ifndef HEADSTART_DETAIL_RANGE_ORDER_HPP
#define HEADSTART_DETAIL_RANGE_ORDER_HPP

#include "bit_generator.hpp"
#include "permutations.hpp"
#include "range_places.hpp"
#include "rotate.hpp"
#include "shuffle.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Algorithms that give the elements of a range another order: the one from
/// behind, the next one, or a random one.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_algorithms {
struct reverser {
  template <bidirectional_iterator It, sentinel_for<It> S>
    requires permutable<It>
  constexpr It operator()(It first, S last) const {
    const It goal = ranges::next(first, last);
    headstart::reverse(detail_algorithms::enter(first),
                       detail_algorithms::enter(goal));
    return goal;
  }
  template <bidirectional_range R>
    requires permutable<iterator_t<R>>
  constexpr borrowed_iterator_t<R> operator()(R &&r) const {
    return (*this)(ranges::begin(r), ranges::end(r));
  }
};

struct shuffler {
  template <random_access_iterator It, sentinel_for<It> S, class Random>
    requires permutable<It> &&
             uniform_random_bit_generator<remove_reference_t<Random>>
  constexpr It operator()(It first, S last, Random &&random) const {
    const It goal = ranges::next(first, last);
    headstart::shuffle(detail_algorithms::enter(first),
                       detail_algorithms::enter(goal), random);
    return goal;
  }
  template <random_access_range R, class Random>
    requires permutable<iterator_t<R>> &&
             uniform_random_bit_generator<remove_reference_t<Random>>
  constexpr borrowed_iterator_t<R> operator()(R &&r, Random &&random) const {
    return (*this)(ranges::begin(r), ranges::end(r), random);
  }
};

/// Goes on to the next order, or back to the one before.
template <bool Forth> struct permuter {
  template <bidirectional_iterator It, sentinel_for<It> S,
            class F = ranges::less, class By = identity>
    requires sortable<It, F, By>
  constexpr in_found_result<It> operator()(It first, S last, F f = {},
                                           By by = {}) const {
    const It goal = ranges::next(first, last);
    const auto from = detail_algorithms::enter(first);
    const auto to = detail_algorithms::enter(goal);
    const auto less = detail_algorithms::ask_order<It>(f, by);
    if constexpr (Forth) {
      return {goal, headstart::next_permutation(from, to, less)};
    } else {
      return {goal, headstart::prev_permutation(from, to, less)};
    }
  }
  template <bidirectional_range R, class F = ranges::less, class By = identity>
    requires sortable<iterator_t<R>, F, By>
  constexpr in_found_result<borrowed_iterator_t<R>>
  operator()(R &&r, F f = {}, By by = {}) const {
    return (*this)(ranges::begin(r), ranges::end(r), static_cast<F &&>(f),
                   static_cast<By &&>(by));
  }
};
} // namespace detail_algorithms

template <class It> using next_permutation_result = in_found_result<It>;
template <class It> using prev_permutation_result = in_found_result<It>;

inline namespace functions {
/// Turns a range round, so that the last element comes first.
inline constexpr detail_algorithms::reverser reverse{};
/// Puts the elements into a random order. Each order is as likely as the
/// others, as far as the generator is good.
inline constexpr detail_algorithms::shuffler shuffle{};
/// Puts the elements into the next order, as words are in a dictionary. After
/// the last order comes the first one again, and `found` is false.
inline constexpr detail_algorithms::permuter<true> next_permutation{};
/// Puts the elements into the order before. Before the first one comes the last
/// one again, and `found` is false.
inline constexpr detail_algorithms::permuter<false> prev_permutation{};
} // namespace functions

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

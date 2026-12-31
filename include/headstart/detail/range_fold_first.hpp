#ifndef HEADSTART_DETAIL_RANGE_FOLD_FIRST_HPP
#define HEADSTART_DETAIL_RANGE_FOLD_FIRST_HPP

#include "optional.hpp"
#include "range_fold.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Joining all elements of a range without a value to begin with. A range may
/// have no elements, so they give an optional.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_algorithms {
/// Joins the elements from the first to the last. The first one is the value to
/// begin with, and the function gets it with the type of the result.
template <class It, class S, class F>
constexpr auto fold_first(It first, const S &last, F &f) {
  using sum = joined<F, iter_value_t<It>, It>;
  using maybe = optional<sum>;
  if (first == last) {
    return in_value_result<It, maybe>{static_cast<It &&>(first), maybe()};
  }
  sum result(*first);
  while (++first != last) {
    result = detail::invoke(f, static_cast<sum &&>(result), *first);
  }
  return in_value_result<It, maybe>{
      static_cast<It &&>(first),
      maybe(in_place, static_cast<sum &&>(result)),
  };
}
template <bool WithPlace> struct first_folder {
  template <input_iterator It, sentinel_for<It> S,
            folds_left<iter_value_t<It>, It> F>
    requires constructible_from<iter_value_t<It>, iter_reference_t<It>>
  [[nodiscard]] constexpr auto operator()(It first, S last, F f) const {
    auto found =
        detail_algorithms::fold_first(static_cast<It &&>(first), last, f);
    if constexpr (WithPlace) {
      return found;
    } else {
      return static_cast<decltype(found.value)>(
          static_cast<decltype(found.value) &&>(found.value));
    }
  }
  template <input_range R, folds_left<range_value_t<R>, iterator_t<R>> F>
    requires constructible_from<range_value_t<R>, range_reference_t<R>>
  [[nodiscard]] constexpr auto operator()(R &&r, F f) const {
    auto found =
        (*this)(ranges::begin(r), ranges::end(r), static_cast<F &&>(f));
    if constexpr (WithPlace) {
      return detail_algorithms::lend<R>(static_cast<decltype(found) &&>(found));
    } else {
      return found; // It may be an iterator, but not one into this range.
    }
  }
};
struct last_folder {
  template <bidirectional_iterator It, sentinel_for<It> S,
            folds_right<iter_value_t<It>, It> F>
    requires constructible_from<iter_value_t<It>, iter_reference_t<It>>
  [[nodiscard]] constexpr auto operator()(It first, S last, F f) const {
    using value = iter_value_t<It>;
    using maybe = optional<joined<flipped<F>, value, It>>;
    It goal = ranges::next(first, last);
    if (first == goal) {
      return maybe();
    }
    --goal;
    return maybe(detail_algorithms::fold_back(first, goal, value(*goal), f));
  }
  template <bidirectional_range R,
            folds_right<range_value_t<R>, iterator_t<R>> F>
    requires constructible_from<range_value_t<R>, range_reference_t<R>>
  [[nodiscard]] constexpr auto operator()(R &&r, F f) const {
    return (*this)(ranges::begin(r), ranges::end(r), static_cast<F &&>(f));
  }
};
} // namespace detail_algorithms

template <class It, class T>
using fold_left_first_with_iter_result = in_value_result<It, T>;

inline namespace functions {
/// The same as fold_left(), but it begins with the first element. Without any
/// there is no result.
inline constexpr detail_algorithms::first_folder<false> fold_left_first{};
/// The same, and says where the range ends.
inline constexpr detail_algorithms::first_folder<true>
    fold_left_first_with_iter{};
/// The same as fold_right(), but it begins with the last element. Without any
/// there is no result.
inline constexpr detail_algorithms::last_folder fold_right_last{};
} // namespace functions

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

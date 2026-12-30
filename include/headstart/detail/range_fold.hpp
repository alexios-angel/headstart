#ifndef HEADSTART_DETAIL_RANGE_FOLD_HPP
#define HEADSTART_DETAIL_RANGE_FOLD_HPP

#include "optional.hpp"
#include "range_shapes.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Joining all elements of a range to one value, from the left or the right.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_algorithms {
/// What comes out when a value is joined with an element.
template <class F, class T, class It>
using joined = decay_t<invoke_result_t<F &, T, iter_reference_t<It>>>;
template <class F, class T, class It, class Result>
concept goes_on_with =
    movable<T> && movable<Result> && convertible_to<T, Result> &&
    invocable<F &, Result, iter_reference_t<It>> &&
    assignable_from<Result &,
                    invoke_result_t<F &, Result, iter_reference_t<It>>>;
/// Whether a function can join a value with one element after the other.
template <class F, class T, class It>
concept folds_left =
    copy_constructible<F> && indirectly_readable<It> &&
    invocable<F &, T, iter_reference_t<It>> &&
    convertible_to<invoke_result_t<F &, T, iter_reference_t<It>>,
                   joined<F, T, It>> &&
    goes_on_with<F, T, It, joined<F, T, It>>;
/// A function whose two arguments change places.
template <class F> struct flipped {
  F &f;
  template <class T, class U>
    requires invocable<F &, U, T>
  constexpr invoke_result_t<F &, U, T> operator()(T &&a, U &&b) const {
    return detail::invoke(f, static_cast<U &&>(b), static_cast<T &&>(a));
  }
};
template <class F, class T, class It>
concept folds_right = copy_constructible<F> && folds_left<flipped<F>, T, It>;

/// Joins the elements from the first to the last. The first member of the
/// result is where the range ends.
template <class It, class S, class T, class F>
constexpr auto fold(It first, const S &last, T value, F &f) {
  using sum = joined<F, T, It>;
  if (first == last) {
    return in_value_result<It, sum>{
        static_cast<It &&>(first),
        sum(static_cast<T &&>(value)),
    };
  }
  sum result = detail::invoke(f, static_cast<T &&>(value), *first);
  while (++first != last) {
    result = detail::invoke(f, static_cast<sum &&>(result), *first);
  }
  return in_value_result<It, sum>{
      static_cast<It &&>(first),
      static_cast<sum &&>(result),
  };
}
/// The same without a value to begin with, which is the first element then. The
/// function gets it with the type of the result.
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
/// Joins the elements from the last to the first.
template <class It, class T, class F>
constexpr auto fold_back(It first, It last, T value, F &f) {
  using sum = joined<flipped<F>, T, It>;
  if (first == last) {
    return sum(static_cast<T &&>(value));
  }
  --last;
  sum result = detail::invoke(f, *last, static_cast<T &&>(value));
  while (first != last) {
    --last;
    result = detail::invoke(f, *last, static_cast<sum &&>(result));
  }
  return result;
}

/// Everything, or only the value, as the name says.
template <bool WithPlace> struct left_folder {
  template <input_iterator It, sentinel_for<It> S, class T = iter_value_t<It>,
            folds_left<T, It> F>
  [[nodiscard]] constexpr auto operator()(It first, S last, T value,
                                          F f) const {
    auto found = detail_algorithms::fold(static_cast<It &&>(first), last,
                                         static_cast<T &&>(value), f);
    if constexpr (WithPlace) {
      return found;
    } else {
      return static_cast<decltype(found.value)>(
          static_cast<decltype(found.value) &&>(found.value));
    }
  }
  template <input_range R, class T = range_value_t<R>,
            folds_left<T, iterator_t<R>> F>
  [[nodiscard]] constexpr auto operator()(R &&r, T value, F f) const {
    auto found = (*this)(ranges::begin(r), ranges::end(r),
                         static_cast<T &&>(value), static_cast<F &&>(f));
    if constexpr (WithPlace) {
      return detail_algorithms::lend<R>(static_cast<decltype(found) &&>(found));
    } else {
      return found; // It may be an iterator, but not one into this range.
    }
  }
};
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
struct right_folder {
  template <bidirectional_iterator It, sentinel_for<It> S,
            class T = iter_value_t<It>, folds_right<T, It> F>
  [[nodiscard]] constexpr auto operator()(It first, S last, T value,
                                          F f) const {
    return detail_algorithms::fold_back(first, ranges::next(first, last),
                                        static_cast<T &&>(value), f);
  }
  template <bidirectional_range R, class T = range_value_t<R>,
            folds_right<T, iterator_t<R>> F>
  [[nodiscard]] constexpr auto operator()(R &&r, T value, F f) const {
    return (*this)(ranges::begin(r), ranges::end(r), static_cast<T &&>(value),
                   static_cast<F &&>(f));
  }
};
struct last_folder {
  template <bidirectional_iterator It, sentinel_for<It> S,
            folds_right<iter_value_t<It>, It> F>
    requires constructible_from<iter_value_t<It>, iter_reference_t<It>>
  [[nodiscard]] constexpr auto operator()(It first, S last, F f) const {
    using value = iter_value_t<It>;
    using maybe = optional<joined<flipped<F>, value, It>>;
    It end = ranges::next(first, last);
    if (first == end) {
      return maybe();
    }
    --end;
    return maybe(detail_algorithms::fold_back(first, end, value(*end), f));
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
using fold_left_with_iter_result = in_value_result<It, T>;
template <class It, class T>
using fold_left_first_with_iter_result = in_value_result<It, T>;

inline namespace functions {
/// Joins a value with the first element, the result with the second one, and so
/// on: f(f(f(value, a), b), c).
inline constexpr detail_algorithms::left_folder<false> fold_left{};
/// The same, and says where the range ends.
inline constexpr detail_algorithms::left_folder<true> fold_left_with_iter{};
/// The same as fold_left(), but it begins with the first element. Without any
/// there is no result.
inline constexpr detail_algorithms::first_folder<false> fold_left_first{};
/// The same, and says where the range ends.
inline constexpr detail_algorithms::first_folder<true>
    fold_left_first_with_iter{};
/// Joins the last element with a value, the one before it with the result, and
/// so on: f(a, f(b, f(c, value))).
inline constexpr detail_algorithms::right_folder fold_right{};
/// The same, but it begins with the last element. Without any there is no
/// result.
inline constexpr detail_algorithms::last_folder fold_right_last{};
} // namespace functions

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

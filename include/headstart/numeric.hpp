#ifndef HEADSTART_NUMERIC_HPP
#define HEADSTART_NUMERIC_HPP

#include "detail/arithmetic.hpp"
#include "detail/contiguous.hpp"
#include "detail/gcd.hpp"
#include "detail/identity.hpp"
#include "detail/midpoint.hpp"
#include "detail/saturating.hpp"

// std has ranges::iota() since C++23, and what it needs takes longer to read
// than all the rest.
#if HEADSTART_STANDARD > 202002L
#include "detail/range_iota.hpp"
#endif

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Sums and other results of whole ranges, and a few functions of numbers. The
/// forms with an execution policy are missing, which would use threads.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
struct by_sum {
  template <class T, class U>
  constexpr auto operator()(T &&a, U &&b) const
      -> decltype(static_cast<T &&>(a) + static_cast<U &&>(b)) {
    return static_cast<T &&>(a) + static_cast<U &&>(b);
  }
};
struct by_difference {
  template <class T, class U>
  constexpr auto operator()(T &&a, U &&b) const
      -> decltype(static_cast<T &&>(a) - static_cast<U &&>(b)) {
    return static_cast<T &&>(a) - static_cast<U &&>(b);
  }
};
struct by_product {
  template <class T, class U>
  constexpr auto operator()(T &&a, U &&b) const
      -> decltype(static_cast<T &&>(a) * static_cast<U &&>(b)) {
    return static_cast<T &&>(a) * static_cast<U &&>(b);
  }
};

/// Gives a value a new one. The sum of two short numbers is an int, and nobody
/// wants to be warned that it becomes a short one again.
template <class T, class Result>
constexpr void set_value(T &value, Result &&result) {
  if constexpr (is_integer<T> || is_float<T>) {
    value = static_cast<T>(result);
  } else {
    value = static_cast<Result &&>(result);
  }
}

/// Whether the elements can be visited in any order. If an iterator makes them
/// when it is asked, what a function gives back may point into one that is gone
/// by the time it is joined with the others.
template <class It>
inline constexpr bool joins_in_any_order =
    level_of<It> >= level::random_access &&
    is_lvalue_reference_v<iter_reference<It>>;

/// Whether both are numbers whose sum is a T.
template <class T, class U,
          bool =
              (is_integer<T> || is_float<T>) && (is_integer<U> || is_float<U>)>
inline constexpr bool takes_sum = false;
template <class T, class U>
inline constexpr bool takes_sum<T, U, true> = is_same_v<decltype(T() + U()), T>;

/// Joins two elements. The sum of two ints may be too large for an int, but not
/// for a long. What isn't a number stays as it is, because only the function
/// knows how it becomes one.
template <class T, class Join, class A, class B>
constexpr T join_two(Join &join, A &&a, B &&b) {
  if constexpr (takes_sum<T, remove_cvref_t<A>>) {
    return static_cast<T>(join(static_cast<T>(a), static_cast<B &&>(b)));
  } else {
    return static_cast<T>(join(static_cast<A &&>(a), static_cast<B &&>(b)));
  }
}
/// Joins what get(i) gives for each number i below `count` to a value. The
/// order is free, so four values grow at once, and none of them has to wait
/// for the others.
template <class T, class Count, class Join, class Get>
constexpr T join_all(T value, Count count, Join &join, const Get &get) {
  Count i = 0;
  if (count >= 8 && !__builtin_is_constant_evaluated()) {
    // The two are four places apart, so that a processor can add several of
    // them side by side.
    const auto two = [&](Count at) -> T {
      return detail::join_two<T>(join, get(at),
                                 get(static_cast<Count>(at + 4)));
    };
    const auto add_two = [&](T &sum, Count at) {
      detail::set_value(sum, join(static_cast<T &&>(sum), two(at)));
    };
    T a = two(0);
    T b = two(1);
    T c = two(2);
    T d = two(3);
    for (i = 8; count - i >= 8; i = static_cast<Count>(i + 8)) {
      add_two(a, i);
      add_two(b, static_cast<Count>(i + 1));
      add_two(c, static_cast<Count>(i + 2));
      add_two(d, static_cast<Count>(i + 3));
    }
    detail::set_value(a, join(static_cast<T &&>(a), static_cast<T &&>(b)));
    detail::set_value(c, join(static_cast<T &&>(c), static_cast<T &&>(d)));
    detail::set_value(a, join(static_cast<T &&>(a), static_cast<T &&>(c)));
    detail::set_value(value,
                      join(static_cast<T &&>(value), static_cast<T &&>(a)));
  }
  for (; i < count; ++i) {
    detail::set_value(value, join(static_cast<T &&>(value), get(i)));
  }
  return value;
}
} // namespace detail

/// Adds all elements to a value, from the first to the last. Another function
/// may stand for the sum.
template <class It, class T, class Add, class... Never>
[[nodiscard]] constexpr T accumulate(It first, It last, T value, Add add,
                                     detail::never<Never>...) {
  for (; first != last; ++first) {
    detail::set_value(value, add(static_cast<T &&>(value), *first));
  }
  return value;
}
template <class It, class T, class... Never>
[[nodiscard]] constexpr T accumulate(It first, It last, T value,
                                     detail::never<Never>...) {
  return headstart::accumulate(first, last, static_cast<T &&>(value),
                               detail::by_sum());
}

/// Adds the products of the elements of two ranges to a value, from the first
/// to the last. Other functions may stand for the sum and the product.
template <class A, class B, class T, class Add, class Multiply, class... Never>
// NOLINTNEXTLINE(readability-function-size): std has as many parameters.
[[nodiscard]] constexpr T inner_product(A first, A last, B other, T value,
                                        Add add, Multiply multiply,
                                        detail::never<Never>...) {
  for (; first != last; ++first) {
    detail::set_value(value,
                      add(static_cast<T &&>(value), multiply(*first, *other)));
    ++other;
  }
  return value;
}
template <class A, class B, class T, class... Never>
[[nodiscard]] constexpr T inner_product(A first, A last, B other, T value,
                                        detail::never<Never>...) {
  return headstart::inner_product(first, last, other, static_cast<T &&>(value),
                                  detail::by_sum(), detail::by_product());
}

/// Adds what a function makes of each element to a value, in any order.
template <class It, class T, class Add, class Function, class... Never>
[[nodiscard]] constexpr T transform_reduce(It first, It last, T value, Add add,
                                           Function f,
                                           detail::never<Never>...) {
  using difference = detail::iter_difference<It>;
  if constexpr (detail::joins_in_any_order<It>) {
    return detail::join_all(static_cast<T &&>(value),
                            static_cast<difference>(last - first), add,
                            [first, &f](const difference i) -> decltype(auto) {
                              return f(first[i]);
                            });
  } else {
    for (; first != last; ++first) {
      detail::set_value(value, add(static_cast<T &&>(value), f(*first)));
    }
    return value;
  }
}
/// The same with a function of two elements, one of each range.
template <class A, class B, class T, class Add, class Multiply, class... Never>
// NOLINTNEXTLINE(readability-function-size): std has as many parameters.
[[nodiscard]] constexpr T transform_reduce(A first, A last, B other, T value,
                                           Add add, Multiply multiply,
                                           detail::never<Never>...) {
  using difference = detail::iter_difference<A>;
  using other_difference = detail::iter_difference<B>;
  if constexpr (detail::joins_in_any_order<A> &&
                detail::joins_in_any_order<B>) {
    return detail::join_all(
        static_cast<T &&>(value), static_cast<difference>(last - first), add,
        [first, other, &multiply](const difference i) -> decltype(auto) {
          return multiply(first[i], other[static_cast<other_difference>(i)]);
        });
  } else {
    return headstart::inner_product(first, last, other,
                                    static_cast<T &&>(value), add, multiply);
  }
}
/// The sum of the products of two ranges, in any order.
template <class A, class B, class T, class... Never>
[[nodiscard]] constexpr T transform_reduce(A first, A last, B other, T value,
                                           detail::never<Never>...) {
  return headstart::transform_reduce(first, last, other,
                                     static_cast<T &&>(value), detail::by_sum(),
                                     detail::by_product());
}

/// Adds all elements to a value, in any order. The value is 0 if it isn't
/// named.
template <class It, class T, class Add, class... Never>
[[nodiscard]] constexpr T reduce(It first, It last, T value, Add add,
                                 detail::never<Never>...) {
  return headstart::transform_reduce(first, last, static_cast<T &&>(value), add,
                                     identity());
}
template <class It, class T, class... Never>
[[nodiscard]] constexpr T reduce(It first, It last, T value,
                                 detail::never<Never>...) {
  return headstart::reduce(first, last, static_cast<T &&>(value),
                           detail::by_sum());
}
template <class It, class... Never>
[[nodiscard]] constexpr detail::iter_value<It> reduce(It first, It last,
                                                      detail::never<Never>...) {
  return headstart::reduce(first, last, detail::iter_value<It>(),
                           detail::by_sum());
}

/// Writes the first element, then the sum of the first two, of the first three
/// and so on. The place for them may be the range itself.
template <class In, class Out, class Add, class... Never>
constexpr Out partial_sum(In first, In last, Out to, Add add,
                          detail::never<Never>...) {
  using value = detail::iter_value<In>;
  if (first == last) {
    return to;
  }
  value sum = *first;
  *to = sum;
  while (++first != last) {
    detail::set_value(sum, add(static_cast<value &&>(sum), *first));
    *++to = sum;
  }
  return ++to;
}
template <class In, class Out, class... Never>
constexpr Out partial_sum(In first, In last, Out to, detail::never<Never>...) {
  return headstart::partial_sum(first, last, to, detail::by_sum());
}
/// Writes the first element, and then how much each one is more than the one
/// before it. The place for them may be the range itself.
template <class In, class Out, class Subtract, class... Never>
constexpr Out adjacent_difference(In first, In last, Out to, Subtract subtract,
                                  detail::never<Never>...) {
  using value = detail::iter_value<In>;
  if (first == last) {
    return to;
  }
  value before = *first;
  *to = before;
  while (++first != last) {
    value next = *first;
    ++to;
    *to = subtract(next, static_cast<value &&>(before));
    before = static_cast<value &&>(next);
  }
  return ++to;
}
template <class In, class Out, class... Never>
constexpr Out adjacent_difference(In first, In last, Out to,
                                  detail::never<Never>...) {
  return headstart::adjacent_difference(first, last, to,
                                        detail::by_difference());
}

/// Writes a value, then what comes out when it is joined with what a function
/// makes of the first element, then with that of the second one, too, and so
/// on. No result has the last element in it. The place may be the range itself.
template <class In, class Out, class T, class Join, class Function,
          class... Never>
// NOLINTNEXTLINE(readability-function-size): std has as many parameters.
constexpr Out transform_exclusive_scan(In first, In last, Out to, T value,
                                       Join join, Function f,
                                       detail::never<Never>...) {
  for (; first != last; ++first) {
    T next = static_cast<T>(join(value, f(*first)));
    *to = static_cast<T &&>(value);
    value = static_cast<T &&>(next);
    ++to;
  }
  return to;
}
template <class In, class Out, class T, class Join, class... Never>
constexpr Out exclusive_scan(In first, In last, Out to, T value, Join join,
                             detail::never<Never>...) {
  return headstart::transform_exclusive_scan(
      first, last, to, static_cast<T &&>(value), join, identity());
}
template <class In, class Out, class T, class... Never>
constexpr Out exclusive_scan(In first, In last, Out to, T value,
                             detail::never<Never>...) {
  return headstart::exclusive_scan(first, last, to, static_cast<T &&>(value),
                                   detail::by_sum());
}

/// Joins a value with what a function makes of the first element and writes the
/// result, then joins that with the second one, and so on. The place may be
/// the range itself.
template <class In, class Out, class Join, class Function, class T,
          class... Never>
// NOLINTNEXTLINE(readability-function-size): std has as many parameters.
constexpr Out transform_inclusive_scan(In first, In last, Out to, Join join,
                                       Function f, T value,
                                       detail::never<Never>...) {
  for (; first != last; ++first) {
    detail::set_value(value, join(static_cast<T &&>(value), f(*first)));
    *to = value;
    ++to;
  }
  return to;
}
template <class In, class Out, class Join, class Function, class... Never>
constexpr Out transform_inclusive_scan(In first, In last, Out to, Join join,
                                       Function f, detail::never<Never>...) {
  if (first == last) {
    return to;
  }
  detail::iter_value<In> value = f(*first);
  *to = value;
  return headstart::transform_inclusive_scan(
      ++first, last, ++to, join, f,
      static_cast<detail::iter_value<In> &&>(value));
}
template <class In, class Out, class Join, class T, class... Never>
constexpr Out inclusive_scan(In first, In last, Out to, Join join, T value,
                             detail::never<Never>...) {
  return headstart::transform_inclusive_scan(first, last, to, join, identity(),
                                             static_cast<T &&>(value));
}
template <class In, class Out, class Join, class... Never>
constexpr Out inclusive_scan(In first, In last, Out to, Join join,
                             detail::never<Never>...) {
  return headstart::transform_inclusive_scan(first, last, to, join, identity());
}
template <class In, class Out, class... Never>
constexpr Out inclusive_scan(In first, In last, Out to,
                             detail::never<Never>...) {
  return headstart::inclusive_scan(first, last, to, detail::by_sum());
}

/// Gives the elements a value, the next one, the one after that and so on.
template <class It, class T, class... Never>
constexpr void iota(It first, It last, T value, detail::never<Never>...) {
  for (; first != last; ++first) {
    *first = value;
    ++value;
  }
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

#ifndef HEADSTART_DETAIL_RANGE_SHAPES_HPP
#define HEADSTART_DETAIL_RANGE_SHAPES_HPP

#include "dangling.hpp"
#include "range_calls.hpp"
#include "range_results.hpp"
#include "range_steps.hpp"
#include "subrange.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The arguments of the algorithms for ranges. Many algorithms have the same
/// ones, and each can be called in two ways: with both ends of a range or with
/// the range itself. So they are written down only once here:
///
///     inline constexpr with_test<finds_first<true>> find_if{};
///
/// The class in the angle brackets does the work. Its run() gets both ends of
/// the range and only one function, in which the projections are already. The
/// end is an iterator, too, if that is known without a walk. `fits` says what
/// else the iterators have to be able to do.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {
namespace detail_algorithms {

/// The end of a range as an iterator if one step leads there, or else as it is.
template <class It, class S> constexpr auto end_of(const It &first, S last) {
  constexpr bool is_near =
      !same_as<It, S> &&
      (assignable_from<It &, S> ||
       (random_access_iterator<It> && sized_sentinel_for<S, It>));
  if constexpr (is_near) {
    return ranges::next(first, last);
  } else {
    return last;
  }
}

/// The type of a result, but without the iterator into the first range.
template <class Result, class It> struct forget {
  using type = Result;
};
template <class It> struct forget<It, It> {
  using type = dangling;
};
template <template <class...> class Result, class It, class... Rest>
struct forget<Result<It, Rest...>, It> {
  using type = Result<dangling, Rest...>;
};
template <class It, class S, subrange_kind Kind>
struct forget<subrange<It, S, Kind>, It> {
  using type = dangling;
};
/// The same for the iterator into the second one of two ranges.
template <class Result, class It> struct forget_other {
  using type = Result;
};
template <class A, class It> struct forget_other<in_in_result<A, It>, It> {
  using type = in_in_result<A, dangling>;
};
template <class A, class It, class Out>
struct forget_other<in_in_out_result<A, It, Out>, It> {
  using type = in_in_out_result<A, dangling, Out>;
};
/// What an algorithm gives back for one or two ranges, without any iterator
/// into one that is gone after the call.
template <class A, class B = A, class Result>
constexpr auto lend(Result &&result) {
  using first = typename conditional_t<borrowed_range<A>, type_identity<Result>,
                                       forget<Result, iterator_t<A>>>::type;
  using both = typename conditional_t<borrowed_range<B>, type_identity<first>,
                                      forget_other<first, iterator_t<B>>>::type;
  return static_cast<both>(static_cast<Result &&>(result));
}

/// What the iterators of an algorithm have to be able to do.
struct for_input {
  template <class It> static constexpr bool fits = true;
};
struct for_forward {
  template <class It> static constexpr bool fits = forward_iterator<It>;
};

/// A test of each element: (first, last, test) or (range, test), and then maybe
/// a projection.
template <class Core> struct with_test {
  template <input_iterator It, sentinel_for<It> S, class By = identity,
            indirect_unary_predicate<projected<It, By>> Test>
    requires(Core::template fits<It>)
  [[nodiscard]] constexpr auto operator()(It first, S last, Test test,
                                          By by = {}) const {
    const auto goal = detail_algorithms::end_of(first, last);
    return Core::run(static_cast<It &&>(first), goal,
                     detail_algorithms::compose(test, by));
  }
  template <input_range R, class By = identity,
            indirect_unary_predicate<projected<iterator_t<R>, By>> Test>
    requires(Core::template fits<iterator_t<R>>)
  [[nodiscard]] constexpr auto operator()(R &&r, Test test, By by = {}) const {
    return detail_algorithms::lend<R>((*this)(ranges::begin(r), ranges::end(r),
                                              static_cast<Test &&>(test),
                                              static_cast<By &&>(by)));
  }
};

/// A value that each element is compared with: (first, last, value) or (range,
/// value), and then maybe a projection.
template <class Core> struct with_value {
  template <input_iterator It, sentinel_for<It> S, class By = identity,
            class T = projected_value_t<It, By>>
    requires(Core::template fits<It>) &&
            indirect_binary_predicate<ranges::equal_to, projected<It, By>,
                                      const T *>
  [[nodiscard]] constexpr auto operator()(It first, S last, const T &value,
                                          By by = {}) const {
    const auto goal = detail_algorithms::end_of(first, last);
    return Core::run(static_cast<It &&>(first), goal, equals<T, By>{value, by});
  }
  template <input_range R, class By = identity,
            class T = projected_value_t<iterator_t<R>, By>>
    requires(Core::template fits<iterator_t<R>>) &&
            indirect_binary_predicate<ranges::equal_to,
                                      projected<iterator_t<R>, By>, const T *>
  [[nodiscard]] constexpr auto operator()(R &&r, const T &value,
                                          By by = {}) const {
    return detail_algorithms::lend<R>((*this)(ranges::begin(r), ranges::end(r),
                                              value, static_cast<By &&>(by)));
  }
};

/// A comparison of the elements of one range with each other: (first, last) or
/// (range), and then maybe a function and a projection. Core::standard is the
/// function if there is none.
template <class Core> struct with_order {
  template <forward_iterator It, sentinel_for<It> S,
            class F = typename Core::standard, class By = identity>
    requires(Core::template fits<It, F, By>)
  [[nodiscard]] constexpr auto operator()(It first, S last, F f = {},
                                          By by = {}) const {
    const auto goal = detail_algorithms::end_of(first, last);
    return Core::run(first, goal, detail_algorithms::compose(f, by));
  }
  template <forward_range R, class F = typename Core::standard,
            class By = identity>
    requires(Core::template fits<iterator_t<R>, F, By>)
  [[nodiscard]] constexpr auto operator()(R &&r, F f = {}, By by = {}) const {
    return detail_algorithms::lend<R>((*this)(ranges::begin(r), ranges::end(r),
                                              static_cast<F &&>(f),
                                              static_cast<By &&>(by)));
  }
};
template <class F, class It, class By>
concept orders = indirect_strict_weak_order<F, projected<It, By>>;
struct for_order {
  using standard = ranges::less;
  template <class It, class F, class By>
  static constexpr bool fits = orders<F, It, By>;
};

/// What the elements of two ranges are compared with. Each range has its own
/// projection.
template <class F, class ByA, class ByB> struct two_sided {
  F &f;
  ByA &by_a;
  ByB &by_b;
  /// A test of an element of the first range and one of the second.
  constexpr auto forth() const {
    return detail_algorithms::compose(f, by_a, by_b);
  }
  /// One of the second and one of the first.
  constexpr auto back() const {
    return detail_algorithms::compose(f, by_b, by_a);
  }
  /// Two of the first.
  constexpr auto inside() const { return detail_algorithms::compose(f, by_a); }
};
/// A comparison of the elements of two ranges: (first, last, other, other_last)
/// or (range, other), and then maybe a function and two projections.
template <class Core> struct with_two {
  template <input_iterator A, sentinel_for<A> AEnd, input_iterator B,
            sentinel_for<B> BEnd, class F = typename Core::standard,
            class ByA = identity, class ByB = identity>
    requires(Core::template fits<A, B, F, ByA, ByB>)
  // NOLINTNEXTLINE(readability-function-size): std has as many parameters.
  [[nodiscard]] constexpr auto operator()(A a, AEnd a_last, B b, BEnd b_last,
                                          F f = {}, ByA by_a = {},
                                          ByB by_b = {}) const {
    const auto a_end = detail_algorithms::end_of(a, a_last);
    const auto b_end = detail_algorithms::end_of(b, b_last);
    return Core::run(static_cast<A &&>(a), a_end, static_cast<B &&>(b), b_end,
                     two_sided<F, ByA, ByB>{f, by_a, by_b});
  }
  template <input_range A, input_range B, class F = typename Core::standard,
            class ByA = identity, class ByB = identity>
    requires(Core::template fits<iterator_t<A>, iterator_t<B>, F, ByA, ByB>)
  [[nodiscard]] constexpr auto operator()(A &&a, B &&b, F f = {}, ByA by_a = {},
                                          ByB by_b = {}) const {
    if constexpr (Core::wants_same_length && sized_range<A> && sized_range<B>) {
      if (ranges::distance(a) != ranges::distance(b)) {
        return false;
      }
    }
    return detail_algorithms::lend<A, B>(
        (*this)(ranges::begin(a), ranges::end(a), ranges::begin(b),
                ranges::end(b), static_cast<F &&>(f), static_cast<ByA &&>(by_a),
                static_cast<ByB &&>(by_b)));
  }
};
struct for_two {
  using standard = ranges::equal_to;
  static constexpr bool wants_same_length = false;
  template <class A, class B, class F, class ByA, class ByB>
  static constexpr bool fits = indirectly_comparable<A, B, F, ByA, ByB>;
};
template <class F, class A, class B, class ByA, class ByB>
concept orders_both =
    indirect_strict_weak_order<F, projected<A, ByA>, projected<B, ByB>>;
struct for_two_in_order {
  using standard = ranges::less;
  static constexpr bool wants_same_length = false;
  template <class A, class B, class F, class ByA, class ByB>
  static constexpr bool fits = orders_both<F, A, B, ByA, ByB>;
};

} // namespace detail_algorithms
} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

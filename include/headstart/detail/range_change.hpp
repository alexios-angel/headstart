#ifndef HEADSTART_DETAIL_RANGE_CHANGE_HPP
#define HEADSTART_DETAIL_RANGE_CHANGE_HPP

#include "bit_generator.hpp"
#include "fill.hpp"
#include "range_shapes.hpp"
#include "shuffle.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Algorithms for ranges that give elements new values: those of a function,
/// those of another range, or the same one for all.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_algorithms {
/// Gives all elements the same value.
struct filler {
  template <class Out, sentinel_for<Out> S, class T = iter_value_t<Out>>
    requires output_iterator<Out, const T &>
  constexpr Out operator()(Out first, S last, const T &value) const {
    const auto goal = detail_algorithms::end_of(first, last);
    if constexpr (same_as<const Out, decltype(goal)>) {
      headstart::fill(first, goal, value);
      return goal;
    } else {
      for (; first != goal; ++first) {
        *first = value;
      }
      return first;
    }
  }
  template <class R, class T = range_value_t<R>>
    requires output_range<R, const T &>
  constexpr borrowed_iterator_t<R> operator()(R &&r, const T &value) const {
    return (*this)(ranges::begin(r), ranges::end(r), value);
  }
};
struct counted_filler {
  template <class Out, class T = iter_value_t<Out>>
    requires output_iterator<Out, const T &>
  constexpr Out operator()(Out first, iter_difference_t<Out> count,
                           const T &value) const {
    return headstart::fill_n(static_cast<Out &&>(first), count, value);
  }
};

/// Gives each element the next result of a function.
struct generator {
  template <input_or_output_iterator Out, sentinel_for<Out> S,
            copy_constructible F>
    requires invocable<F &> && indirectly_writable<Out, invoke_result_t<F &>>
  constexpr Out operator()(Out first, S last, F next) const {
    for (; first != last; ++first) {
      *first = detail::invoke(next);
    }
    return first;
  }
  template <class R, copy_constructible F>
    requires invocable<F &> && output_range<R, invoke_result_t<F &>>
  constexpr borrowed_iterator_t<R> operator()(R &&r, F next) const {
    return (*this)(ranges::begin(r), ranges::end(r), static_cast<F &&>(next));
  }
};
struct counted_generator {
  template <input_or_output_iterator Out, copy_constructible F>
    requires invocable<F &> && indirectly_writable<Out, invoke_result_t<F &>>
  constexpr Out operator()(Out first, iter_difference_t<Out> count,
                           F next) const {
    for (; count > 0; --count) {
      *first = detail::invoke(next);
      ++first;
    }
    return first;
  }
};

/// Gives all elements that pass a test the same value.
template <class It, class S, class Test, class T>
constexpr It replace_some(It first, const S &last, const Test &test,
                          const T &value) {
  for (; first != last; ++first) {
    if (test(*first)) {
      *first = value;
    }
  }
  return first;
}
struct replacer {
  template <input_iterator It, sentinel_for<It> S, class By = identity,
            class T = projected_value_t<It, By>, class U = iter_value_t<It>>
    requires indirectly_writable<It, const U &> &&
             indirect_binary_predicate<ranges::equal_to, projected<It, By>,
                                       const T *>
  constexpr It operator()(It first, S last, const T &old, const U &value,
                          By by = {}) const {
    return detail_algorithms::replace_some(static_cast<It &&>(first), last,
                                           equals<T, By>{old, by}, value);
  }
  template <input_range R, class By = identity,
            class T = projected_value_t<iterator_t<R>, By>,
            class U = range_value_t<R>>
    requires indirectly_writable<iterator_t<R>, const U &> &&
             indirect_binary_predicate<ranges::equal_to,
                                       projected<iterator_t<R>, By>, const T *>
  constexpr borrowed_iterator_t<R>
  operator()(R &&r, const T &old, const U &value, By by = {}) const {
    return detail_algorithms::replace_some(ranges::begin(r), ranges::end(r),
                                           equals<T, By>{old, by}, value);
  }
};
struct replacer_by_test {
  template <input_iterator It, sentinel_for<It> S, class By = identity,
            indirect_unary_predicate<projected<It, By>> Test,
            class T = iter_value_t<It>>
    requires indirectly_writable<It, const T &>
  constexpr It operator()(It first, S last, Test test, const T &value,
                          By by = {}) const {
    return detail_algorithms::replace_some(static_cast<It &&>(first), last,
                                           detail_algorithms::compose(test, by),
                                           value);
  }
  template <input_range R, class By = identity,
            indirect_unary_predicate<projected<iterator_t<R>, By>> Test,
            class T = range_value_t<R>>
    requires indirectly_writable<iterator_t<R>, const T &>
  constexpr borrowed_iterator_t<R> operator()(R &&r, Test test, const T &value,
                                              By by = {}) const {
    return detail_algorithms::replace_some(ranges::begin(r), ranges::end(r),
                                           detail_algorithms::compose(test, by),
                                           value);
  }
};

/// Writes what a function makes of each element, or of one of each range.
struct transformer {
  template <input_iterator It, sentinel_for<It> S, weakly_incrementable Out,
            copy_constructible F, class By = identity>
    requires indirectly_writable<Out, indirect_result_t<F &, projected<It, By>>>
  constexpr in_out_result<It, Out> operator()(It first, S last, Out to, F f,
                                              By by = {}) const {
    for (; first != last; ++first) {
      *to = detail::invoke(f, detail::invoke(by, *first));
      ++to;
    }
    return {static_cast<It &&>(first), static_cast<Out &&>(to)};
  }
  template <input_range R, weakly_incrementable Out, copy_constructible F,
            class By = identity>
    requires indirectly_writable<
        Out, indirect_result_t<F &, projected<iterator_t<R>, By>>>
  constexpr in_out_result<borrowed_iterator_t<R>, Out>
  operator()(R &&r, Out to, F f, By by = {}) const {
    return (*this)(ranges::begin(r), ranges::end(r), static_cast<Out &&>(to),
                   static_cast<F &&>(f), static_cast<By &&>(by));
  }
  template <input_iterator A, sentinel_for<A> AEnd, input_iterator B,
            sentinel_for<B> BEnd, weakly_incrementable Out,
            copy_constructible F, class ByA = identity, class ByB = identity>
    requires indirectly_writable<
        Out, indirect_result_t<F &, projected<A, ByA>, projected<B, ByB>>>
  constexpr in_in_out_result<A, B, Out>
  // NOLINTNEXTLINE(readability-function-size): std has as many parameters.
  operator()(A a, AEnd a_last, B b, BEnd b_last, Out to, F f, ByA by_a = {},
             ByB by_b = {}) const {
    for (; a != a_last && b != b_last; ++a) {
      *to =
          detail::invoke(f, detail::invoke(by_a, *a), detail::invoke(by_b, *b));
      ++to;
      ++b;
    }
    return {
        static_cast<A &&>(a),
        static_cast<B &&>(b),
        static_cast<Out &&>(to),
    };
  }
  template <input_range A, input_range B, weakly_incrementable Out,
            copy_constructible F, class ByA = identity, class ByB = identity>
    requires indirectly_writable<
        Out, indirect_result_t<F &, projected<iterator_t<A>, ByA>,
                               projected<iterator_t<B>, ByB>>>
  constexpr in_in_out_result<borrowed_iterator_t<A>, borrowed_iterator_t<B>,
                             Out>
  operator()(A &&a, B &&b, Out to, F f, ByA by_a = {}, ByB by_b = {}) const {
    return (*this)(ranges::begin(a), ranges::end(a), ranges::begin(b),
                   ranges::end(b), static_cast<Out &&>(to),
                   static_cast<F &&>(f), static_cast<ByA &&>(by_a),
                   static_cast<ByB &&>(by_b));
  }
};

/// Exchanges the elements of two ranges until one of them ends.
struct range_swapper {
  template <input_iterator A, sentinel_for<A> AEnd, input_iterator B,
            sentinel_for<B> BEnd>
    requires indirectly_swappable<A, B>
  constexpr in_in_result<A, B> operator()(A a, AEnd a_last, B b,
                                          BEnd b_last) const {
    for (; a != a_last && b != b_last; ++a) {
      ranges::iter_swap(a, b);
      ++b;
    }
    return {static_cast<A &&>(a), static_cast<B &&>(b)};
  }
  template <input_range A, input_range B>
    requires indirectly_swappable<iterator_t<A>, iterator_t<B>>
  constexpr in_in_result<borrowed_iterator_t<A>, borrowed_iterator_t<B>>
  operator()(A &&a, B &&b) const {
    return (*this)(ranges::begin(a), ranges::end(a), ranges::begin(b),
                   ranges::end(b));
  }
};

/// Copies some elements that are chosen at random.
struct sampler {
  template <input_iterator It, sentinel_for<It> S, weakly_incrementable Out,
            class Random>
    requires(forward_iterator<It> || random_access_iterator<Out>) &&
            indirectly_copyable<It, Out> &&
            uniform_random_bit_generator<remove_reference_t<Random>>
  constexpr Out operator()(It first, S last, Out to,
                           iter_difference_t<It> count, Random &&random) const {
    const auto wanted = static_cast<unsigned long long>(count > 0 ? count : 0);
    if constexpr (forward_iterator<It>) {
      const auto all = ranges::distance(first, last);
      return detail::sample_known(first, static_cast<unsigned long long>(all),
                                  static_cast<Out &&>(to), wanted, random);
    } else {
      return detail::sample_once(static_cast<It &&>(first), last, to, wanted,
                                 random);
    }
  }
  template <input_range R, weakly_incrementable Out, class Random>
    requires(forward_range<R> || random_access_iterator<Out>) &&
            indirectly_copyable<iterator_t<R>, Out> &&
            uniform_random_bit_generator<remove_reference_t<Random>>
  constexpr Out operator()(R &&r, Out to, range_difference_t<R> count,
                           Random &&random) const {
    return (*this)(ranges::begin(r), ranges::end(r), static_cast<Out &&>(to),
                   count, random);
  }
};
} // namespace detail_algorithms

template <class It, class Out>
using unary_transform_result = in_out_result<It, Out>;
template <class A, class B, class Out>
using binary_transform_result = in_in_out_result<A, B, Out>;
template <class A, class B> using swap_ranges_result = in_in_result<A, B>;

inline namespace functions {
/// Gives all elements of a range the same value. Returns the end.
inline constexpr detail_algorithms::filler fill{};
/// Gives this many elements the same value, none if the number is negative.
/// Returns the place behind them.
inline constexpr detail_algorithms::counted_filler fill_n{};
/// Gives each element the next result of a function. Returns the end.
inline constexpr detail_algorithms::generator generate{};
/// The same for this many elements, none if the number is negative.
inline constexpr detail_algorithms::counted_generator generate_n{};
/// Gives all elements that have one value another one. Returns the end.
inline constexpr detail_algorithms::replacer replace{};
/// Gives all elements that pass a test the same value. Returns the end.
inline constexpr detail_algorithms::replacer_by_test replace_if{};
/// Writes what a function makes of each element, or of one element of each of
/// two ranges, until one of them ends.
inline constexpr detail_algorithms::transformer transform{};
/// Exchanges the elements of two ranges, until one of them ends.
inline constexpr detail_algorithms::range_swapper swap_ranges{};
/// Copies this many elements that are chosen at random, or all if there aren't
/// so many. Each choice is as likely as the others.
inline constexpr detail_algorithms::sampler sample{};
} // namespace functions

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

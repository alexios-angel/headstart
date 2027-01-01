#ifndef HEADSTART_DETAIL_RANGE_COPY_HPP
#define HEADSTART_DETAIL_RANGE_COPY_HPP

#include "changed_copies.hpp"
#include "neighbors.hpp"
#include "range_shapes.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Algorithms for ranges that write to another place.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_algorithms {

/// Both ends of a range or the range itself, and then a place to write to.
template <class Core> struct writer {
  template <input_iterator It, sentinel_for<It> S, weakly_incrementable Out>
    requires(Core::template fits<It, Out>)
  constexpr in_out_result<It, Out> operator()(It first, S last, Out to) const {
    const auto goal = detail_algorithms::end_of(first, last);
    return Core::run(static_cast<It &&>(first), goal, static_cast<Out &&>(to));
  }
  template <input_range R, weakly_incrementable Out>
    requires(Core::template fits<iterator_t<R>, Out>)
  constexpr in_out_result<borrowed_iterator_t<R>, Out>
  operator()(R &&r, Out to) const {
    return (*this)(ranges::begin(r), ranges::end(r), static_cast<Out &&>(to));
  }
};
struct copies {
  template <class It, class Out>
  static constexpr bool fits = indirectly_copyable<It, Out>;
  template <class It, class S, class Out>
  static constexpr in_out_result<It, Out> run(It first, const S &last, Out to) {
    if constexpr (same_as<It, S>) {
      return {last, headstart::copy(first, last, static_cast<Out &&>(to))};
    } else {
      for (; first != last; ++first) {
        *to = *first;
        ++to;
      }
      return {static_cast<It &&>(first), static_cast<Out &&>(to)};
    }
  }
};
/// Whether the elements move as the classic algorithms move them.
template <class It, class S>
concept moves_plainly = same_as<It, S> && !detail_iter_move::moves_itself<It &>;
struct moves {
  template <class It, class Out>
  static constexpr bool fits = indirectly_movable<It, Out>;
  template <class It, class S, class Out>
  static constexpr in_out_result<It, Out> run(It first, const S &last, Out to) {
    if constexpr (moves_plainly<It, S>) {
      return {last, headstart::move(first, last, static_cast<Out &&>(to))};
    } else {
      for (; first != last; ++first) {
        *to = ranges::iter_move(first);
        ++to;
      }
      return {static_cast<It &&>(first), static_cast<Out &&>(to)};
    }
  }
};
struct copies_back {
  template <class It, class Out>
  static constexpr bool fits =
      bidirectional_iterator<It> && bidirectional_iterator<Out> &&
      indirectly_copyable<It, Out>;
  template <class It, class S, class Out>
  static constexpr in_out_result<It, Out> run(It first, const S &last, Out to) {
    const It goal = ranges::next(first, last);
    return {goal, headstart::copy_backward(first, goal, to)};
  }
};
struct moves_back {
  template <class It, class Out>
  static constexpr bool fits =
      bidirectional_iterator<It> && bidirectional_iterator<Out> &&
      indirectly_movable<It, Out>;
  template <class It, class S, class Out>
  static constexpr in_out_result<It, Out> run(It first, const S &last, Out to) {
    const It goal = ranges::next(first, last);
    if constexpr (moves_plainly<It, It>) {
      return {goal, headstart::move_backward(first, goal, to)};
    } else {
      for (It it = goal; it != first;) {
        --it;
        *--to = ranges::iter_move(it);
      }
      return {goal, to};
    }
  }
};
struct copies_turned {
  template <class It, class Out>
  static constexpr bool fits =
      bidirectional_iterator<It> && indirectly_copyable<It, Out>;
  template <class It, class S, class Out>
  static constexpr in_out_result<It, Out> run(It first, const S &last, Out to) {
    const It goal = ranges::next(first, last);
    return {
        goal,
        headstart::reverse_copy(first, goal, static_cast<Out &&>(to)),
    };
  }
};

struct counted_copier {
  template <input_iterator It, weakly_incrementable Out>
    requires indirectly_copyable<It, Out>
  constexpr in_out_result<It, Out> operator()(It first, iter_difference_t<It> n,
                                              Out to) const {
    if constexpr (random_access_iterator<It>) {
      const It last = first + (n > 0 ? n : iter_difference_t<It>(0));
      return copies::run(first, last, static_cast<Out &&>(to));
    } else {
      for (; n > 0; --n) {
        *to = *first;
        ++first;
        ++to;
      }
      return {static_cast<It &&>(first), static_cast<Out &&>(to)};
    }
  }
};
struct rotating_copier {
  template <forward_iterator It, sentinel_for<It> S, weakly_incrementable Out>
    requires indirectly_copyable<It, Out>
  constexpr in_out_result<It, Out> operator()(It first, It middle, S last,
                                              Out to) const {
    const auto goal = detail_algorithms::end_of(middle, last);
    auto front = copies::run(middle, goal, static_cast<Out &&>(to));
    auto back = copies::run(first, middle, static_cast<Out &&>(front.out));
    return {static_cast<It &&>(front.in), static_cast<Out &&>(back.out)};
  }
  template <forward_range R, weakly_incrementable Out>
    requires indirectly_copyable<iterator_t<R>, Out>
  constexpr in_out_result<borrowed_iterator_t<R>, Out>
  operator()(R &&r, iterator_t<R> middle, Out to) const {
    return (*this)(ranges::begin(r), static_cast<iterator_t<R> &&>(middle),
                   ranges::end(r), static_cast<Out &&>(to));
  }
};

/// Copies the elements for which a test gives this answer.
template <bool Answer, class It, class S, class Out, class Test>
constexpr in_out_result<It, Out> copy_some(It first, const S &last, Out to,
                                           const Test &test) {
  for (; first != last; ++first) {
    if (test(*first) == Answer) {
      *to = *first;
      ++to;
    }
  }
  return {static_cast<It &&>(first), static_cast<Out &&>(to)};
}
template <bool Answer> struct chooser {
  template <input_iterator It, sentinel_for<It> S, weakly_incrementable Out,
            class By = identity,
            indirect_unary_predicate<projected<It, By>> Test>
    requires indirectly_copyable<It, Out>
  constexpr in_out_result<It, Out> operator()(It first, S last, Out to,
                                              Test test, By by = {}) const {
    return detail_algorithms::copy_some<Answer>(
        static_cast<It &&>(first), last, static_cast<Out &&>(to),
        detail_algorithms::compose(test, by));
  }
  template <input_range R, weakly_incrementable Out, class By = identity,
            indirect_unary_predicate<projected<iterator_t<R>, By>> Test>
    requires indirectly_copyable<iterator_t<R>, Out>
  constexpr in_out_result<borrowed_iterator_t<R>, Out>
  operator()(R &&r, Out to, Test test, By by = {}) const {
    return detail_algorithms::copy_some<Answer>(
        ranges::begin(r), ranges::end(r), static_cast<Out &&>(to),
        detail_algorithms::compose(test, by));
  }
};
/// Copies all elements but those with this value.
struct value_dropper {
  template <input_iterator It, sentinel_for<It> S, weakly_incrementable Out,
            class By = identity, class T = projected_value_t<It, By>>
    requires indirectly_copyable<It, Out> &&
             indirect_binary_predicate<ranges::equal_to, projected<It, By>,
                                       const T *>
  constexpr in_out_result<It, Out>
  operator()(It first, S last, Out to, const T &value, By by = {}) const {
    return detail_algorithms::copy_some<false>(static_cast<It &&>(first), last,
                                               static_cast<Out &&>(to),
                                               equals<T, By>{value, by});
  }
  template <input_range R, weakly_incrementable Out, class By = identity,
            class T = projected_value_t<iterator_t<R>, By>>
    requires indirectly_copyable<iterator_t<R>, Out> &&
             indirect_binary_predicate<ranges::equal_to,
                                       projected<iterator_t<R>, By>, const T *>
  constexpr in_out_result<borrowed_iterator_t<R>, Out>
  operator()(R &&r, Out to, const T &value, By by = {}) const {
    return detail_algorithms::copy_some<false>(ranges::begin(r), ranges::end(r),
                                               static_cast<Out &&>(to),
                                               equals<T, By>{value, by});
  }
};

/// Copies all elements, but writes a value for those that pass a test.
template <class It, class S, class Out, class Test, class T>
constexpr in_out_result<It, Out> copy_replaced(It first, const S &last, Out to,
                                               const Test &test,
                                               const T &value) {
  for (; first != last; ++first) {
    if (test(*first)) {
      *to = value;
    } else {
      *to = *first;
    }
    ++to;
  }
  return {static_cast<It &&>(first), static_cast<Out &&>(to)};
}
struct replacing_copier_by_test {
  template <input_iterator It, sentinel_for<It> S, class Out,
            class By = identity,
            indirect_unary_predicate<projected<It, By>> Test,
            class T = iter_value_t<Out>>
    requires indirectly_copyable<It, Out> && output_iterator<Out, const T &>
  constexpr in_out_result<It, Out> operator()(It first, S last, Out to,
                                              Test test, const T &value,
                                              By by = {}) const {
    return detail_algorithms::copy_replaced(
        static_cast<It &&>(first), last, static_cast<Out &&>(to),
        detail_algorithms::compose(test, by), value);
  }
  template <input_range R, class Out, class By = identity,
            indirect_unary_predicate<projected<iterator_t<R>, By>> Test,
            class T = iter_value_t<Out>>
    requires indirectly_copyable<iterator_t<R>, Out> &&
             output_iterator<Out, const T &>
  constexpr in_out_result<borrowed_iterator_t<R>, Out>
  operator()(R &&r, Out to, Test test, const T &value, By by = {}) const {
    return detail_algorithms::copy_replaced(
        ranges::begin(r), ranges::end(r), static_cast<Out &&>(to),
        detail_algorithms::compose(test, by), value);
  }
};
struct replacing_copier {
  template <input_iterator It, sentinel_for<It> S, class Out,
            class By = identity, class T = projected_value_t<It, By>,
            class U = iter_value_t<Out>>
    requires indirectly_copyable<It, Out> && output_iterator<Out, const U &> &&
             indirect_binary_predicate<ranges::equal_to, projected<It, By>,
                                       const T *>
  constexpr in_out_result<It, Out> operator()(It first, S last, Out to,
                                              const T &old, const U &value,
                                              By by = {}) const {
    return detail_algorithms::copy_replaced(static_cast<It &&>(first), last,
                                            static_cast<Out &&>(to),
                                            equals<T, By>{old, by}, value);
  }
  template <input_range R, class Out, class By = identity,
            class T = projected_value_t<iterator_t<R>, By>,
            class U = iter_value_t<Out>>
    requires indirectly_copyable<iterator_t<R>, Out> &&
             output_iterator<Out, const U &> &&
             indirect_binary_predicate<ranges::equal_to,
                                       projected<iterator_t<R>, By>, const T *>
  constexpr in_out_result<borrowed_iterator_t<R>, Out>
  operator()(R &&r, Out to, const T &old, const U &value, By by = {}) const {
    return detail_algorithms::copy_replaced(ranges::begin(r), ranges::end(r),
                                            static_cast<Out &&>(to),
                                            equals<T, By>{old, by}, value);
  }
};

/// Copies the elements that pass a test to one place and the others to another.
struct splitting_copier {
  template <input_iterator It, sentinel_for<It> S, weakly_incrementable Out,
            weakly_incrementable Rest, class By = identity,
            indirect_unary_predicate<projected<It, By>> Test>
    requires indirectly_copyable<It, Out> && indirectly_copyable<It, Rest>
  constexpr in_out_out_result<It, Out, Rest>
  operator()(It first, S last, Out to, Rest rest, Test test, By by = {}) const {
    const auto passes = detail_algorithms::compose(test, by);
    for (; first != last; ++first) {
      if (passes(*first)) {
        *to = *first;
        ++to;
      } else {
        *rest = *first;
        ++rest;
      }
    }
    return {
        static_cast<It &&>(first),
        static_cast<Out &&>(to),
        static_cast<Rest &&>(rest),
    };
  }
  template <input_range R, weakly_incrementable Out, weakly_incrementable Rest,
            class By = identity,
            indirect_unary_predicate<projected<iterator_t<R>, By>> Test>
    requires indirectly_copyable<iterator_t<R>, Out> &&
             indirectly_copyable<iterator_t<R>, Rest>
  constexpr in_out_out_result<borrowed_iterator_t<R>, Out, Rest>
  operator()(R &&r, Out to, Rest rest, Test test, By by = {}) const {
    return (*this)(ranges::begin(r), ranges::end(r), static_cast<Out &&>(to),
                   static_cast<Rest &&>(rest), static_cast<Test &&>(test),
                   static_cast<By &&>(by));
  }
};

/// Whether an element can be read again where it was copied to.
template <class It, class Out>
concept reads_back =
    input_iterator<Out> && same_as<iter_value_t<It>, iter_value_t<Out>>;
/// Whether the last element that was copied can be read again: where it came
/// from, where it went to, or because it is kept.
template <class It, class Out>
concept keeps_last = forward_iterator<It> || reads_back<It, Out> ||
                     indirectly_copyable_storable<It, Out>;
struct changes_copier {
  template <
      input_iterator It, sentinel_for<It> S, weakly_incrementable Out,
      class By = identity,
      indirect_equivalence_relation<projected<It, By>> Same = ranges::equal_to>
    requires indirectly_copyable<It, Out> && keeps_last<It, Out>
  constexpr in_out_result<It, Out> operator()(It first, S last, Out to,
                                              Same f = {}, By by = {}) const {
    const auto same = detail_algorithms::compose(f, by);
    if (first == last) {
      // Nothing to copy.
    } else if constexpr (forward_iterator<It>) {
      detail::copy_changes(first, last, to, same);
    } else if constexpr (reads_back<It, Out>) {
      detail::copy_changes_back(first, last, to, same);
    } else {
      detail::copy_changes_once<iter_value_t<It>>(first, last, to, same);
    }
    return {static_cast<It &&>(first), static_cast<Out &&>(to)};
  }
  template <input_range R, weakly_incrementable Out, class By = identity,
            indirect_equivalence_relation<projected<iterator_t<R>, By>> Same =
                ranges::equal_to>
    requires indirectly_copyable<iterator_t<R>, Out> &&
             keeps_last<iterator_t<R>, Out>
  constexpr in_out_result<borrowed_iterator_t<R>, Out>
  operator()(R &&r, Out to, Same f = {}, By by = {}) const {
    return (*this)(ranges::begin(r), ranges::end(r), static_cast<Out &&>(to),
                   static_cast<Same &&>(f), static_cast<By &&>(by));
  }
};
} // namespace detail_algorithms

template <class It, class Out> using copy_result = in_out_result<It, Out>;
template <class It, class Out> using copy_n_result = in_out_result<It, Out>;
template <class It, class Out> using copy_if_result = in_out_result<It, Out>;
template <class It, class Out>
using copy_backward_result = in_out_result<It, Out>;
template <class It, class Out> using move_result = in_out_result<It, Out>;
template <class It, class Out>
using move_backward_result = in_out_result<It, Out>;
template <class It, class Out>
using reverse_copy_result = in_out_result<It, Out>;
template <class It, class Out>
using rotate_copy_result = in_out_result<It, Out>;
template <class It, class Out>
using remove_copy_result = in_out_result<It, Out>;
template <class It, class Out>
using remove_copy_if_result = in_out_result<It, Out>;
template <class It, class Out>
using replace_copy_result = in_out_result<It, Out>;
template <class It, class Out>
using replace_copy_if_result = in_out_result<It, Out>;
template <class It, class Out>
using unique_copy_result = in_out_result<It, Out>;
template <class It, class Out, class Rest>
using partition_copy_result = in_out_out_result<It, Out, Rest>;

inline namespace functions {
/// Copies a range to another place, from the first element to the last. The new
/// place may begin before the old one and overlap with it.
inline constexpr detail_algorithms::writer<detail_algorithms::copies> copy{};
/// Copies this many elements, none if the number is negative.
inline constexpr detail_algorithms::counted_copier copy_n{};
/// Copies a range so that it ends at the new place, from the last element to
/// the first. The new place may end behind the old one and overlap with it.
inline constexpr detail_algorithms::writer<detail_algorithms::copies_back>
    copy_backward{};
/// Moves the values of a range to another place, as copy() copies them.
inline constexpr detail_algorithms::writer<detail_algorithms::moves> move{};
/// Moves the values of a range so that they end at the new place, as
/// copy_backward() copies them.
inline constexpr detail_algorithms::writer<detail_algorithms::moves_back>
    move_backward{};
/// Copies a range so that its last element comes first.
inline constexpr detail_algorithms::writer<detail_algorithms::copies_turned>
    reverse_copy{};
/// Copies a range so that `middle` comes first, and what is before it behind
/// the last element.
inline constexpr detail_algorithms::rotating_copier rotate_copy{};
/// Copies the elements that pass a test.
inline constexpr detail_algorithms::chooser<true> copy_if{};
/// Copies the elements that don't pass a test.
inline constexpr detail_algorithms::chooser<false> remove_copy_if{};
/// Copies all elements but those with this value.
inline constexpr detail_algorithms::value_dropper remove_copy{};
/// Copies a range, with another value for the elements that have this one.
inline constexpr detail_algorithms::replacing_copier replace_copy{};
/// Copies a range, with the same value for all elements that pass a test.
inline constexpr detail_algorithms::replacing_copier_by_test replace_copy_if{};
/// Copies the elements that pass a test to one place, and the others to another
/// one.
inline constexpr detail_algorithms::splitting_copier partition_copy{};
/// Copies a range, but only the first of several elements in a row that are the
/// same.
inline constexpr detail_algorithms::changes_copier unique_copy{};
} // namespace functions

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

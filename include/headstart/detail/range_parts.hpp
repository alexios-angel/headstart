#ifndef HEADSTART_DETAIL_RANGE_PARTS_HPP
#define HEADSTART_DETAIL_RANGE_PARTS_HPP

#include "range_shapes.hpp"
#include "search.hpp"
#include "subrange.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Algorithms that find a part of a range, and give both ends of it. If there
/// is no such part, they give the end of the range twice.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_algorithms {
template <class It, class S, subrange_kind Kind>
struct forget<subrange<It, S, Kind>, It> {
  using type = dangling;
};
template <class It>
constexpr subrange<It> as_range(const detail::part_of<It> &part) {
  return {part.first, part.last};
}

/// The last element for which a test has this answer, and all behind it.
template <bool Answer> struct finds_last : for_forward {
  template <class It, class S, class Test>
  static constexpr subrange<It> run(It first, S last, Test test) {
    if constexpr (bidirectional_iterator<It>) {
      return finds_last::from_behind(first, ranges::next(first, last), test);
    } else {
      return finds_last::in_order(first, last, test);
    }
  }

private:
  template <class It, class Test>
  static constexpr subrange<It> from_behind(It first, It last, Test &test) {
    for (It it = last; it != first;) {
      if (test(*--it) == Answer) {
        return {it, last};
      }
    }
    return {last, last};
  }
  template <class It, class S, class Test>
  static constexpr subrange<It> in_order(It first, S last, Test &test) {
    bool is_found = false;
    It found = first;
    for (; first != last; ++first) {
      if (test(*first) == Answer) {
        is_found = true;
        found = first;
      }
    }
    return {is_found ? found : first, first};
  }
};

/// Where a range has another one in it.
struct for_word {
  using standard = ranges::equal_to;
  static constexpr bool wants_same_length = false;
  template <class A, class B, class F, class ByA, class ByB>
  static constexpr bool fits = forward_iterator<A> && forward_iterator<B> &&
                               indirectly_comparable<A, B, F, ByA, ByB>;
};
struct finds_word : for_word {
  template <class A, class AEnd, class B, class BEnd, class With>
  static constexpr subrange<A> run(A a, AEnd a_end, B b, BEnd b_end,
                                   With with) {
    const auto same = with.forth();
    if constexpr (same_as<A, AEnd> && same_as<B, BEnd> &&
                  same_as<decltype(same), const detail::by_equality> &&
                  detail::finds_words<A, B>) {
      if (!__builtin_is_constant_evaluated() && a != a_end && b != b_end) {
        const A found = detail::find_letters(a, a_end, b, b_end);
        return {found, found == a_end ? a_end : found + (b_end - b)};
      }
    }
    return detail_algorithms::as_range(
        detail::find_word(a, a_end, b, b_end, same));
  }
};
struct finds_last_word : for_word {
  template <class A, class AEnd, class B, class BEnd, class With>
  static constexpr subrange<A> run(A a, AEnd a_end, B b, BEnd b_end,
                                   With with) {
    const auto same = with.forth();
    if constexpr (bidirectional_iterator<A>) {
      const A end = ranges::next(a, a_end);
      if (b == b_end) {
        return {end, end};
      }
      return detail_algorithms::as_range(
          detail::find_last_word(a, end, b, b_end, same));
    } else {
      if (b == b_end) {
        ranges::advance(a, a_end);
        return {a, a};
      }
      return detail_algorithms::as_range(
          detail::walk_to_last_word(a, a_end, b, b_end, same));
    }
  }
};

/// This many elements in a row that are the same as a value: (first, last,
/// count, value) or (range, count, value), and then maybe a function and a
/// projection.
struct finds_run {
  template <forward_iterator It, sentinel_for<It> S, class F = ranges::equal_to,
            class By = identity, class T = projected_value_t<It, By>>
    requires indirectly_comparable<It, const T *, F, By>
  // NOLINTNEXTLINE(readability-function-size): std has as many parameters.
  [[nodiscard]] constexpr subrange<It>
  operator()(It first, S last, iter_difference_t<It> count, const T &value,
             F f = {}, By by = {}) const {
    if (!(count > 0)) {
      return {first, first};
    }
    identity same;
    const auto is_same = detail_algorithms::compose(f, by, same);
    const auto passes = [&](const It &it) { return is_same(*it, value); };
    const auto end = detail_algorithms::end_of(first, last);
    if constexpr (random_access_iterator<It> &&
                  same_as<It, decay_t<decltype(end)>>) {
      const It found = detail::find_run(first, end, count, passes);
      return {found, found == end ? end : found + count};
    } else {
      return detail_algorithms::as_range(
          detail::walk_to_run(first, end, count, passes));
    }
  }
  template <forward_range R, class F = ranges::equal_to, class By = identity,
            class T = projected_value_t<iterator_t<R>, By>>
    requires indirectly_comparable<iterator_t<R>, const T *, F, By>
  [[nodiscard]] constexpr borrowed_subrange_t<R>
  operator()(R &&r, range_difference_t<R> count, const T &value, F f = {},
             By by = {}) const {
    return (*this)(ranges::begin(r), ranges::end(r), count, value,
                   static_cast<F &&>(f), static_cast<By &&>(by));
  }
};
} // namespace detail_algorithms

inline namespace functions {
/// The last element with this value, and all behind it.
inline constexpr detail_algorithms::with_value<
    detail_algorithms::finds_last<true>>
    find_last{};
/// The last element that passes a test, and all behind it.
inline constexpr detail_algorithms::with_test<
    detail_algorithms::finds_last<true>>
    find_last_if{};
/// The last element that doesn't pass a test, and all behind it.
inline constexpr detail_algorithms::with_test<
    detail_algorithms::finds_last<false>>
    find_last_if_not{};
/// Where a range has another one in it for the first time.
inline constexpr detail_algorithms::with_two<detail_algorithms::finds_word>
    search{};
/// Where a range has another one in it for the last time. Nothing is never
/// found.
inline constexpr detail_algorithms::with_two<detail_algorithms::finds_last_word>
    find_end{};
/// Where this many elements in a row have the same value for the first time.
inline constexpr detail_algorithms::finds_run search_n{};
} // namespace functions

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

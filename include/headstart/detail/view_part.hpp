#ifndef HEADSTART_DETAIL_VIEW_PART_HPP
#define HEADSTART_DETAIL_VIEW_PART_HPP

#include "empty_view.hpp"
#include "range_steps.hpp"
#include "subrange.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Parts of views that need no new view around them: the first elements of a
/// span are a span.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_view {

/// So many elements, or all if the range has fewer. A row of numbers can have
/// more of them than a distance can say, so this compares without a sign. Then
/// a number below 0 counts as more than all.
template <class R>
constexpr range_difference_t<R> at_most(R &range, range_difference_t<R> n) {
  const auto all =
      static_cast<detail::unsigned_of<range_size_t<R>>>(ranges::size(range));
  return static_cast<detail::unsigned_of<range_difference_t<R>>>(n) < all
             ? n
             : static_cast<range_difference_t<R>>(all);
}

/// How to take the first elements of a view, or all but these. A view that can
/// do it without help specialises this with two functions:
///
///     static constexpr auto first(const V &view, range_difference_t<V> n);
///     static constexpr auto rest(const V &view, range_difference_t<V> n);
template <class V> struct part_of {};

/// For a view that is made of its two ends.
template <class V, class Part = V> struct part_between_ends {
  [[nodiscard]] static constexpr Part first(const V &from,
                                            range_difference_t<V> n) {
    return Part(ranges::begin(from),
                ranges::begin(from) + detail_view::at_most(from, n));
  }
  [[nodiscard]] static constexpr Part rest(const V &from,
                                           range_difference_t<V> n) {
    return Part(ranges::begin(from) + detail_view::at_most(from, n),
                ranges::end(from));
  }
};

template <class T, size_t Extent>
struct part_of<span<T, Extent>>
    : part_between_ends<span<T, Extent>, span<T, static_cast<size_t>(-1)>> {};

template <class Char, class Traits>
struct part_of<basic_string_view<Char, Traits>>
    : part_between_ends<basic_string_view<Char, Traits>> {};

template <random_access_iterator It, class S>
struct part_of<subrange<It, S, subrange_kind::sized>> {
  using view_type = subrange<It, S, subrange_kind::sized>;
  using count_type = iter_difference_t<It>;

  [[nodiscard]] static constexpr subrange<It> first(const view_type &from,
                                                    count_type n) {
    return subrange<It>(from.begin(),
                        from.begin() + detail_view::at_most(from, n));
  }
  /// The kind says that the size is known. It is only told where the two ends
  /// don't know it themselves.
  [[nodiscard]] static constexpr view_type rest(const view_type &from,
                                                count_type n) {
    const count_type gone = detail_view::at_most(from, n);
    if constexpr (sized_sentinel_for<S, It>) {
      return view_type(from.begin() + gone, from.end());
    } else {
      using size_type = decltype(from.size());
      return view_type(from.begin() + gone, from.end(),
                       from.size() - static_cast<size_type>(gone));
    }
  }
};

template <class T> struct part_of<empty_view<T>> {
  [[nodiscard]] static constexpr empty_view<T> first(empty_view<T> /*view*/,
                                                     ptrdiff_t /*n*/) {
    return {};
  }
  [[nodiscard]] static constexpr empty_view<T> rest(empty_view<T> /*view*/,
                                                    ptrdiff_t /*n*/) {
    return {};
  }
};

} // namespace detail_view

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

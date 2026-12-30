#ifndef HEADSTART_DETAIL_ADJACENT_VIEW_HPP
#define HEADSTART_DETAIL_ADJACENT_VIEW_HPP

#include "all_view.hpp"
#include "empty_view.hpp"
#include "range_steps.hpp"
#include "together.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Neighbors as a tuple: views::adjacent and views::pairwise.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_adjacent {
template <class T, size_t> using same = T;
template <class It, class Parts> struct row_of;
template <class It, size_t... I> struct row_of<It, index_sequence<I...>> {
  using type = tuple<same<It, I>...>;
};
/// The iterators of so many neighbors.
template <class It, size_t N>
using row = typename row_of<It, make_index_sequence<N>>::type;

/// The first one at a place, and the others behind it, as far as the range
/// goes.
template <class It, class S, size_t... I>
constexpr auto from_first(It first, const S &last,
                          index_sequence<I...> /*others*/) {
  row<It, sizeof...(I) + 1> all{};
  headstart::get<0>(all) = static_cast<It &&>(first);
  (static_cast<void>(headstart::get<I + 1>(all) =
                         ranges::next(headstart::get<I>(all), 1, last)),
   ...);
  return all;
}
/// The last one at the end of a range, and the others in front of it. If the
/// range can't go back, all are at the end: only the last one is ever asked.
template <class It, size_t... I>
constexpr auto from_last([[maybe_unused]] const It &first, It last,
                         index_sequence<I...> /*others*/) {
  constexpr size_t n = sizeof...(I);
  row<It, n + 1> all{};
  if constexpr (bidirectional_iterator<It>) {
    headstart::get<n>(all) = static_cast<It &&>(last);
    (static_cast<void>(headstart::get<n - 1 - I>(all) =
                           ranges::prev(headstart::get<n - I>(all), 1, first)),
     ...);
  } else {
    (static_cast<void>(headstart::get<I>(all) = last), ...);
    headstart::get<n>(all) = static_cast<It &&>(last);
  }
  return all;
}

template <class R> constexpr auto size_of(R &base, size_t others) {
  using size = decltype(ranges::size(base));
  using count = common_type_t<size, size_t>;
  const auto all = static_cast<count>(ranges::size(base));
  return static_cast<size>(all < others ? 0 : all - others);
}
} // namespace detail_adjacent

/// Each element together with the N - 1 behind it. There is none for a range
/// that has less than N.
template <forward_range V, size_t N>
  requires view<V> && (N > 0)
class adjacent_view : public view_interface<adjacent_view<V, N>> {
  template <bool Const> class iterator;
  template <bool Const>
  using sentinel =
      detail_walk::end_along<iterator<Const>, iterator<!Const>, Const,
                             sentinel_t<detail::maybe_const<Const, V>>>;
  static constexpr make_index_sequence<N - 1> others{};

  HEADSTART_NO_UNIQUE_ADDRESS V base_ = V();

  template <bool Const, class R> static constexpr auto end_of(R &base) {
    if constexpr (common_range<R>) {
      return iterator<Const>(detail_adjacent::from_last(
          ranges::begin(base), ranges::end(base), others));
    } else {
      return sentinel<Const>(ranges::end(base));
    }
  }

public:
  adjacent_view()
    requires default_initializable<V>
  = default;
  constexpr explicit adjacent_view(V base) : base_(static_cast<V &&>(base)) {}

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }

  [[nodiscard]] constexpr auto begin()
    requires(!detail_view::simple<V>)
  {
    return iterator<false>(detail_adjacent::from_first(
        ranges::begin(base_), ranges::end(base_), others));
  }
  [[nodiscard]] constexpr auto begin() const
    requires range<const V>
  {
    return iterator<true>(detail_adjacent::from_first(
        ranges::begin(base_), ranges::end(base_), others));
  }
  [[nodiscard]] constexpr auto end()
    requires(!detail_view::simple<V>)
  {
    return adjacent_view::end_of<false>(base_);
  }
  [[nodiscard]] constexpr auto end() const
    requires range<const V>
  {
    return adjacent_view::end_of<true>(base_);
  }

  [[nodiscard]] constexpr auto size()
    requires sized_range<V>
  {
    return detail_adjacent::size_of(base_, N - 1);
  }
  [[nodiscard]] constexpr auto size() const
    requires sized_range<const V>
  {
    return detail_adjacent::size_of(base_, N - 1);
  }
};
template <class V, size_t N>
inline constexpr bool enable_borrowed_range<adjacent_view<V, N>> =
    enable_borrowed_range<V>;

template <forward_range V, size_t N>
  requires view<V> && (N > 0)
template <bool Const>
class adjacent_view<V, N>::iterator
    : public detail_walk::shown_together<
          iterator<Const>,
          detail_adjacent::row<iterator_t<detail::maybe_const<Const, V>>, N>,
          make_index_sequence<N>, N - 1,
          detail_walk::strength<detail::maybe_const<Const, V>>,
          detail::level::input> {
  using above = typename iterator::shown_together;
  using place = iterator_t<detail::maybe_const<Const, V>>;
  using all_places = detail_adjacent::row<place, N>;

  friend adjacent_view;
  friend class iterator<!Const>;
  constexpr explicit iterator(all_places at)
      : above(static_cast<all_places &&>(at)) {}

public:
  iterator() = default;
  constexpr iterator(iterator<!Const> other)
    requires Const && convertible_to<iterator_t<V>, place>
      : above(all_places(static_cast<detail_adjacent::row<iterator_t<V>, N> &&>(
            other.places))) {}

  /// The last one of the neighbors gets to the end first.
  [[nodiscard]] constexpr const place &base() const noexcept {
    return headstart::get<N - 1>(this->places);
  }
};

namespace views {
namespace detail_adjacent {
template <size_t N> struct adaptor : range_adaptor_closure<adaptor<N>> {
  /// None is a parameter so that the class is only made where it is needed.
  template <viewable_range R, class None = tuple<>>
    requires forward_range<R>
  [[nodiscard]] constexpr auto operator()(R &&range) const {
    if constexpr (N == 0) {
      return empty_view<None>();
    } else {
      return adjacent_view<all_t<R>, N>(views::all(static_cast<R &&>(range)));
    }
  }
};
} // namespace detail_adjacent
/// Each element together with those behind it, as a tuple of N references:
///
///     for (auto [a, b, c] : numbers | hs::views::adjacent<3>) { ... }
template <size_t N> inline constexpr detail_adjacent::adaptor<N> adjacent{};
inline constexpr detail_adjacent::adaptor<2> pairwise{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

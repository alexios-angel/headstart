#ifndef HEADSTART_DETAIL_ADJACENT_TRANSFORM_VIEW_HPP
#define HEADSTART_DETAIL_ADJACENT_TRANSFORM_VIEW_HPP

#include "adjacent_view.hpp"
#include "called_together.hpp"
#include "zip_transform_view.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What a function makes of neighbors: views::adjacent_transform and
/// views::pairwise_transform.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_adjacent {
template <class F, class R, class Parts> struct call;
template <class F, class R, size_t... I>
struct call<F, R, index_sequence<I...>> {
  static constexpr bool works =
      detail_walk::calls_with<F, same<range_reference_t<R>, I>...>;
  template <class Function>
  using result = invoke_result_t<Function &, same<range_reference_t<R>, I>...>;
};
/// A function for so many neighbors in a range.
template <class F, class R, size_t N>
concept calls = call<F, R, make_index_sequence<N>>::works;
template <class F, class R, size_t N>
using result = typename call<F, R, make_index_sequence<N>>::template result<F>;
} // namespace detail_adjacent

/// What a function gives for each element and the N - 1 behind it.
template <forward_range V, move_constructible F, size_t N>
  requires view<V> && (N > 0) && detail::is_object<F> &&
           detail_adjacent::calls<F, V, N>
class adjacent_transform_view
    : public view_interface<adjacent_transform_view<V, F, N>> {
  template <bool Const> class iterator;
  template <bool Const>
  using sentinel =
      detail_walk::end_along<iterator<Const>, iterator<!Const>, Const,
                             sentinel_t<detail::maybe_const<Const, V>>>;
  static constexpr make_index_sequence<N - 1> others{};

  HEADSTART_NO_UNIQUE_ADDRESS detail::movable_box<F> function_;
  HEADSTART_NO_UNIQUE_ADDRESS V base_ = V();

  template <bool Const, class View> static constexpr auto begin_of(View &view) {
    return iterator<Const>(
        detail_adjacent::from_first(ranges::begin(view.base_),
                                    ranges::end(view.base_), others),
        __builtin_addressof(*view.function_));
  }
  template <bool Const, class View> static constexpr auto end_of(View &view) {
    if constexpr (common_range<detail::maybe_const<Const, V>>) {
      return iterator<Const>(
          detail_adjacent::from_last(ranges::begin(view.base_),
                                     ranges::end(view.base_), others),
          __builtin_addressof(*view.function_));
    } else {
      return sentinel<Const>(ranges::end(view.base_));
    }
  }

public:
  adjacent_transform_view() = default;
  constexpr explicit adjacent_transform_view(V base, F function)
      : function_(in_place, static_cast<F &&>(function)),
        base_(static_cast<V &&>(base)) {}

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }

  [[nodiscard]] constexpr auto begin() {
    return adjacent_transform_view::begin_of<false>(*this);
  }
  [[nodiscard]] constexpr auto begin() const
    requires range<const V> && detail_adjacent::calls<const F, const V, N>
  {
    return adjacent_transform_view::begin_of<true>(*this);
  }
  [[nodiscard]] constexpr auto end() {
    return adjacent_transform_view::end_of<false>(*this);
  }
  [[nodiscard]] constexpr auto end() const
    requires range<const V> && detail_adjacent::calls<const F, const V, N>
  {
    return adjacent_transform_view::end_of<true>(*this);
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

template <forward_range V, move_constructible F, size_t N>
  requires view<V> && (N > 0) && detail::is_object<F> &&
           detail_adjacent::calls<F, V, N>
template <bool Const>
class adjacent_transform_view<V, F, N>::iterator
    : public detail_walk::called_together<
          iterator<Const>,
          detail_adjacent::row<iterator_t<detail::maybe_const<Const, V>>, N>,
          make_index_sequence<N>, N - 1,
          detail_walk::strength<detail::maybe_const<Const, V>>,
          detail_walk::strength_of_results<
              detail::maybe_const<Const, V>,
              detail_adjacent::result<detail::maybe_const<Const, F>,
                                      detail::maybe_const<Const, V>, N>>,
          detail::maybe_const<Const, F>> {
  using above = typename iterator::called_together;
  using place = iterator_t<detail::maybe_const<Const, V>>;
  using all_places = detail_adjacent::row<place, N>;

  friend adjacent_transform_view;
  friend class iterator<!Const>;
  using above::above;

public:
  iterator() = default;
  constexpr iterator(iterator<!Const> other)
    requires Const && convertible_to<iterator_t<V>, place>
      : above(all_places(static_cast<detail_adjacent::row<iterator_t<V>, N> &&>(
                  other.places)),
              other.function) {}

  /// The last one of the neighbors gets to the end first.
  [[nodiscard]] constexpr const place &base() const noexcept {
    return headstart::get<N - 1>(this->places);
  }
};

namespace views {
namespace detail_adjacent {
template <size_t N>
struct transform_adaptor
    : ranges::detail_pipe::takes_argument<transform_adaptor<N>> {
  using ranges::detail_pipe::takes_argument<transform_adaptor>::operator();
  template <viewable_range R, class F>
    requires(N > 0) && forward_range<R>
  [[nodiscard]] constexpr auto operator()(R &&range, F &&function) const
      -> adjacent_transform_view<all_t<R>, decay_t<F>, N> {
    return adjacent_transform_view<all_t<R>, decay_t<F>, N>(
        views::all(static_cast<R &&>(range)), static_cast<F &&>(function));
  }
  /// Of no neighbors at all there is no result.
  template <viewable_range R, class F>
    requires(N == 0) && forward_range<R>
  [[nodiscard]] constexpr auto operator()(R && /*range*/, F &&function) const {
    return views::zip_transform(static_cast<F &&>(function));
  }
};
} // namespace detail_adjacent
/// What a function gives for each element and those behind it:
///
///     numbers | hs::views::adjacent_transform<2>(hs::minus<>())
template <size_t N>
inline constexpr detail_adjacent::transform_adaptor<N> adjacent_transform{};
inline constexpr detail_adjacent::transform_adaptor<2> pairwise_transform{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

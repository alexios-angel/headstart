#ifndef HEADSTART_DETAIL_ZIP_TRANSFORM_VIEW_HPP
#define HEADSTART_DETAIL_ZIP_TRANSFORM_VIEW_HPP

#include "called_together.hpp"
#include "zip_view.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What a function makes of the elements of several ranges:
/// views::zip_transform.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_zip {
template <class F, class... R>
using result = invoke_result_t<F &, range_reference_t<R>...>;
/// A function for one element of each range that gives something.
template <class F, class... R>
concept calls = detail_walk::calls_with<F, range_reference_t<R>...>;

/// For algorithms of C++17 a view of results is as weak as one that makes its
/// elements, unless the function gives an object that is there.
template <class F, class... R>
inline constexpr level strength_of_results =
    strength<R...> < level::forward ? level::none
    : !is_reference_v<result<F, R...>>
        ? level::input
        : detail_walk::least(detail_walk::old_strength<R>...);

template <class Self, bool Const, class F, class... V>
using called = detail_walk::called_together<
    Self, tuple<iterator_t<detail::maybe_const<Const, V>>...>,
    index_sequence_for<V...>, speaker<detail::maybe_const<Const, V>...>,
    strength<detail::maybe_const<Const, V>...>,
    strength_of_results<detail::maybe_const<Const, F>,
                        detail::maybe_const<Const, V>...>,
    detail::maybe_const<Const, F>>;
} // namespace detail_zip

/// What a function gives for the first elements of all ranges, then for the
/// second ones, and so on. It is called whenever somebody looks at an element.
template <move_constructible F, class... V>
  requires(sizeof...(V) > 0 && detail_packs::are_input_views<V...>) &&
          detail::is_object<F> && detail_zip::calls<F, V...>
class zip_transform_view : public view_interface<zip_transform_view<F, V...>> {
  template <bool Const> class iterator;
  template <bool Const>
  using sentinel =
      detail_zip::ends<iterator<Const>, iterator<!Const>, Const, V...>;
  using rows = zip_view<V...>;

  HEADSTART_NO_UNIQUE_ADDRESS detail::movable_box<F> function_;
  rows rows_;

  template <bool Const, class View, class Places>
  static constexpr auto at(View &view, Places places) {
    return iterator<Const>(static_cast<Places &&>(places),
                           __builtin_addressof(*view.function_));
  }
  template <bool Const, class View> static constexpr auto end_of(View &view) {
    if constexpr (common_range<detail::maybe_const<Const, rows>>) {
      return zip_transform_view::at<Const>(view, view.rows_.end().base());
    } else {
      return sentinel<Const>(view.rows_.end().base());
    }
  }

public:
  zip_transform_view() = default;
  constexpr explicit zip_transform_view(F function, V... views)
      : function_(in_place, static_cast<F &&>(function)),
        rows_(static_cast<V &&>(views)...) {}

  [[nodiscard]] constexpr auto begin() {
    return zip_transform_view::at<false>(*this, rows_.begin().base());
  }
  [[nodiscard]] constexpr auto begin() const
    requires range<const zip_view<V...>> &&
             detail_zip::calls<const F, const V...>
  {
    return zip_transform_view::at<true>(*this, rows_.begin().base());
  }
  [[nodiscard]] constexpr auto end() {
    return zip_transform_view::end_of<false>(*this);
  }
  [[nodiscard]] constexpr auto end() const
    requires range<const zip_view<V...>> &&
             detail_zip::calls<const F, const V...>
  {
    return zip_transform_view::end_of<true>(*this);
  }

  [[nodiscard]] constexpr auto size()
    requires sized_range<zip_view<V...>>
  {
    return rows_.size();
  }
  [[nodiscard]] constexpr auto size() const
    requires sized_range<const zip_view<V...>>
  {
    return rows_.size();
  }
};
template <class F, class... R>
zip_transform_view(F, R &&...) -> zip_transform_view<F, views::all_t<R>...>;

template <move_constructible F, class... V>
  requires(sizeof...(V) > 0 && detail_packs::are_input_views<V...>) &&
          detail::is_object<F> && detail_zip::calls<F, V...>
template <bool Const>
// The parentheses are for Visual Studio 2022, as in zip_view.
class zip_transform_view<F, V...>::iterator
    : public detail_zip::called<iterator<(Const)>, (Const), F, V...> {
  using above = typename iterator::called_together;
  using all_places = tuple<iterator_t<detail::maybe_const<Const, V>>...>;

  friend zip_transform_view;
  friend class iterator<!Const>;
  using above::above;

public:
  iterator() = default;
  constexpr iterator(iterator<!Const> other)
    requires Const
             && detail_packs::turn_into<tuple<iterator_t<V>...>, all_places>
      : above(all_places(static_cast<tuple<iterator_t<V>...> &&>(other.places)),
              other.function) {}
};

namespace views {
namespace detail_zip_transform {
struct maker {
  /// Of no range at all there is no result.
  template <class F>
    requires move_constructible<decay_t<F>> &&
             regular_invocable<decay_t<F> &> &&
             detail::is_object<decay_t<invoke_result_t<decay_t<F> &>>>
  [[nodiscard]] constexpr auto operator()(F && /*function*/) const noexcept {
    return empty_view<decay_t<invoke_result_t<decay_t<F> &>>>();
  }
  template <class F, class... R>
    requires(sizeof...(R) > 0 && detail_packs::become_input_views<R...>)
  [[nodiscard]] constexpr auto operator()(F &&function, R &&...ranges) const
      -> zip_transform_view<decay_t<F>, all_t<R>...> {
    return zip_transform_view<decay_t<F>, all_t<R>...>(
        static_cast<F &&>(function), views::all(static_cast<R &&>(ranges))...);
  }
};
} // namespace detail_zip_transform
/// What a function gives for one element of each range:
///
///     hs::views::zip_transform(hs::plus<>(), prices, taxes)
inline constexpr detail_zip_transform::maker zip_transform{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

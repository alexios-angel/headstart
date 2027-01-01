#ifndef HEADSTART_DETAIL_ZIP_VIEW_HPP
#define HEADSTART_DETAIL_ZIP_VIEW_HPP

#include "all_view.hpp"
#include "empty_view.hpp"
#include "together.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Several ranges side by side: views::zip.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_zip {
using detail::level;

/// Whether the end can be an iterator. If all ranges can go back, it has to be
/// as far from the beginning in each of them.
template <class... R>
inline constexpr bool ends_alike =
    (sizeof...(R) == 1 && (common_range<R> && ...)) ||
    (!(bidirectional_range<R> && ...) && (common_range<R> && ...)) ||
    ((random_access_range<R> && ...) && (sized_range<R> && ...));

template <class... R>
inline constexpr level strength =
    detail_walk::least(detail_walk::strength<R>...);
/// For an algorithm of C++17 it is as weak as one that makes its elements.
template <class... R>
inline constexpr level old_strength =
    strength<R...> >= level::forward ? level::input : level::none;
template <class... R>
inline constexpr size_t speaker =
    strength<R...> >= level::bidirectional ? 0 : sizeof...(R);

// The bases of an iterator and of an end. They get Const and the ranges side by
// side, because Visual Studio 2019 breaks down when it counts `maybe_const`s.
template <class Self, bool Const, class... V>
using shown = detail_walk::shown_together<
    Self, tuple<iterator_t<detail::maybe_const<Const, V>>...>,
    index_sequence_for<V...>, speaker<detail::maybe_const<Const, V>...>,
    strength<detail::maybe_const<Const, V>...>,
    old_strength<detail::maybe_const<Const, V>...>>;
template <class It, class Other, bool Const, class... V>
using ends =
    detail_walk::ends_together<It, Other, Const, index_sequence_for<V...>,
                               sentinel_t<detail::maybe_const<Const, V>>...>;

/// The size of the shortest range.
template <class Views, size_t... I>
constexpr auto size_of(Views &views, index_sequence<I...> /*parts*/) {
  using size = detail::unsigned_of<
      common_type_t<decltype(ranges::size(headstart::get<I>(views)))...>>;
  return detail_walk::least(
      static_cast<size>(ranges::size(headstart::get<I>(views)))...);
}
} // namespace detail_zip

/// The first elements of all ranges, then the second ones, and so on. It is as
/// long as the shortest range.
template <class... V>
  requires(sizeof...(V) > 0 && detail_packs::are_input_views<V...>)
class zip_view : public view_interface<zip_view<V...>> {
  template <bool Const> class iterator;
  template <bool Const>
  using sentinel =
      detail_zip::ends<iterator<Const>, iterator<!Const>, Const, V...>;
  static constexpr bool simple = (detail_view::simple<V> && ...);
  static constexpr index_sequence_for<V...> parts{};

  tuple<V...> views_;

  template <bool Const, class Views, size_t... I>
  static constexpr auto begin_of(Views &views, index_sequence<I...> /*parts*/) {
    return iterator<Const>(tuple<iterator_t<detail::maybe_const<Const, V>>...>(
        ranges::begin(headstart::get<I>(views))...));
  }
  template <bool Const, class Views, size_t... I>
  static constexpr auto end_of(Views &views,
                               [[maybe_unused]] index_sequence<I...> all) {
    if constexpr (!detail_zip::ends_alike<detail::maybe_const<Const, V>...>) {
      return sentinel<Const>(
          tuple<sentinel_t<detail::maybe_const<Const, V>>...>(
              ranges::end(headstart::get<I>(views))...));
    } else if constexpr ((random_access_range<detail::maybe_const<Const, V>> &&
                          ...)) {
      return zip_view::begin_of<Const>(views, all) +
             static_cast<iter_difference_t<iterator<Const>>>(
                 detail_zip::size_of(views, all));
    } else {
      return iterator<Const>(
          tuple<iterator_t<detail::maybe_const<Const, V>>...>(
              ranges::end(headstart::get<I>(views))...));
    }
  }

public:
  zip_view() = default;
  constexpr explicit zip_view(V... views)
      : views_(static_cast<V &&>(views)...) {}

  [[nodiscard]] constexpr auto begin()
    requires(!simple)
  {
    return zip_view::begin_of<false>(views_, parts);
  }
  [[nodiscard]] constexpr auto begin() const
    requires detail_packs::are_ranges<const V...>
  {
    return zip_view::begin_of<true>(views_, parts);
  }
  [[nodiscard]] constexpr auto end()
    requires(!simple)
  {
    return zip_view::end_of<false>(views_, parts);
  }
  [[nodiscard]] constexpr auto end() const
    requires detail_packs::are_ranges<const V...>
  {
    return zip_view::end_of<true>(views_, parts);
  }

  [[nodiscard]] constexpr auto size()
    requires detail_packs::are_sized<V...>
  {
    return detail_zip::size_of(views_, parts);
  }
  [[nodiscard]] constexpr auto size() const
    requires detail_packs::are_sized<const V...>
  {
    return detail_zip::size_of(views_, parts);
  }
};
template <class... R> zip_view(R &&...) -> zip_view<views::all_t<R>...>;
template <class... V>
inline constexpr bool enable_borrowed_range<zip_view<V...>> =
    (enable_borrowed_range<V> && ...);

template <class... V>
  requires(sizeof...(V) > 0 && detail_packs::are_input_views<V...>)
template <bool Const>
// Behind a pack, Visual Studio 2022 finds Const here only in parentheses.
class zip_view<V...>::iterator
    : public detail_zip::shown<iterator<(Const)>, (Const), V...> {
  using above = typename iterator::shown_together;
  using all_places = tuple<iterator_t<detail::maybe_const<Const, V>>...>;

  friend zip_view;
  friend class iterator<!Const>;
  constexpr explicit iterator(all_places at)
      : above(static_cast<all_places &&>(at)) {}

public:
  iterator() = default;
  constexpr iterator(iterator<!Const> other)
    requires Const
             && detail_packs::turn_into<tuple<iterator_t<V>...>, all_places>
      : above(
            all_places(static_cast<tuple<iterator_t<V>...> &&>(other.places))) {
  }
};

namespace views {
namespace detail_zip {
struct maker {
  /// Of no range at all. It is a template, so that only a program that asks
  /// for it makes the class.
  template <class None = tuple<>>
  [[nodiscard]] constexpr empty_view<None> operator()() const noexcept {
    return {};
  }
  template <class... R>
    requires(sizeof...(R) > 0 && detail_packs::become_input_views<R...>)
  [[nodiscard]] constexpr auto operator()(R &&...ranges) const {
    return zip_view<all_t<R>...>(views::all(static_cast<R &&>(ranges))...);
  }
};
} // namespace detail_zip
/// Goes through several ranges at once, up to the end of the shortest one:
///
///     for (auto [name, age] : hs::views::zip(names, ages)) { ... }
inline constexpr detail_zip::maker zip{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

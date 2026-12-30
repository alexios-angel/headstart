#ifndef HEADSTART_DETAIL_ELEMENTS_VIEW_HPP
#define HEADSTART_DETAIL_ELEMENTS_VIEW_HPP

#include "all_view.hpp"
#include "pair.hpp"
#include "view_iterator.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// One part of each element, such as the key of each pair: views::elements,
/// views::keys and views::values.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_elements {
/// Whether a type has a part with this number, as a pair has 0 and 1.
template <class T, size_t N>
concept has_part = requires { tuple_size<T>::value; } &&
                   (N < tuple_size<T>::value) && requires(T whole) {
                     {
                       get<N>(whole)
                     } -> convertible_to<const tuple_element_t<N, T> &>;
                   };
/// Whether the part can stay when the whole is gone.
template <class T, size_t N>
concept lets_go =
    is_reference_v<T> || move_constructible<tuple_element_t<N, T>>;

template <size_t N, class It>
[[nodiscard]] constexpr decltype(auto) part_of(const It &it) {
  using whole = iter_reference_t<It>;
  if constexpr (is_reference_v<whole>) {
    return get<N>(*it);
  } else {
    return static_cast<remove_cv_t<tuple_element_t<N, whole>>>(get<N>(*it));
  }
}
template <size_t N, class It>
using part_type = decltype(detail_elements::part_of<N>(declval<const It &>()));
} // namespace detail_elements

/// Part number N of each element.
template <input_range V, size_t N>
  requires view<V> && detail_elements::has_part<range_value_t<V>, N> &&
           detail_elements::has_part<remove_reference_t<range_reference_t<V>>,
                                     N> &&
           detail_elements::lets_go<range_reference_t<V>, N>
class elements_view : public view_interface<elements_view<V, N>> {
  template <bool Const> class iterator;
  template <bool Const>
  using sentinel = detail_walk::end_along<
      iterator<Const>, conditional_t<range<const V>, iterator<!Const>, void>,
      Const, sentinel_t<detail::maybe_const<Const, V>>>;

  HEADSTART_NO_UNIQUE_ADDRESS V base_ = V();

public:
  elements_view()
    requires default_initializable<V>
  = default;
  constexpr explicit elements_view(V base) : base_(static_cast<V &&>(base)) {}

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }

  [[nodiscard]] constexpr auto begin()
    requires(!detail_view::simple<V>)
  {
    return iterator<false>(ranges::begin(base_));
  }
  [[nodiscard]] constexpr auto begin() const
    requires range<const V>
  {
    return iterator<true>(ranges::begin(base_));
  }
  [[nodiscard]] constexpr auto end()
    requires(!detail_view::simple<V>)
  {
    if constexpr (common_range<V>) {
      return iterator<false>(ranges::end(base_));
    } else {
      return sentinel<false>(ranges::end(base_));
    }
  }
  [[nodiscard]] constexpr auto end() const
    requires range<const V>
  {
    if constexpr (common_range<const V>) {
      return iterator<true>(ranges::end(base_));
    } else {
      return sentinel<true>(ranges::end(base_));
    }
  }

  [[nodiscard]] constexpr auto size()
    requires sized_range<V>
  {
    return ranges::size(base_);
  }
  [[nodiscard]] constexpr auto size() const
    requires sized_range<const V>
  {
    return ranges::size(base_);
  }
};
template <class V, size_t N>
inline constexpr bool enable_borrowed_range<elements_view<V, N>> =
    enable_borrowed_range<V>;
/// The first part of each element, such as the keys of a map.
template <class R> using keys_view = elements_view<R, 0>;
/// The second part of each element, such as the values of a map.
template <class R> using values_view = elements_view<R, 1>;

template <input_range V, size_t N>
  requires view<V> && detail_elements::has_part<range_value_t<V>, N> &&
           detail_elements::has_part<remove_reference_t<range_reference_t<V>>,
                                     N> &&
           detail_elements::lets_go<range_reference_t<V>, N>
template <bool Const>
class elements_view<V, N>::iterator
    : public detail_walk::along<
          iterator<Const>, iterator_t<detail::maybe_const<Const, V>>,
          detail_walk::strength<detail::maybe_const<Const, V>>,
          detail_walk::strength_of_results<
              detail::maybe_const<Const, V>,
              detail_elements::part_type<
                  N, iterator_t<detail::maybe_const<Const, V>>>>> {
  using below = detail::maybe_const<Const, V>;

  friend class iterator<!Const>;

public:
  using value_type = remove_cvref_t<tuple_element_t<N, range_value_t<below>>>;

  iterator()
    requires default_initializable<iterator_t<below>>
  = default;
  constexpr explicit iterator(iterator_t<below> inner)
      : iterator::along(static_cast<iterator_t<below> &&>(inner)) {}
  constexpr iterator(iterator<!Const> other)
    requires Const && convertible_to<iterator_t<V>, iterator_t<below>>
      : iterator::along(static_cast<iterator_t<V> &&>(other.current)) {}

  [[nodiscard]] constexpr decltype(auto) operator*() const {
    return detail_elements::part_of<N>(this->current);
  }
  [[nodiscard]] constexpr decltype(auto)
  operator[](range_difference_t<below> n) const
    requires random_access_range<below>
  {
    return detail_elements::part_of<N>(this->current + n);
  }
};

namespace views {
namespace detail_elements {
template <size_t N> struct adaptor : range_adaptor_closure<adaptor<N>> {
  template <viewable_range R>
  [[nodiscard]] constexpr auto operator()(R &&range) const
      -> elements_view<all_t<R>, N> {
    return elements_view<all_t<R>, N>(views::all(static_cast<R &&>(range)));
  }
};
} // namespace detail_elements
/// Part number N of each element, for ranges of pairs, tuples and arrays.
template <size_t N> inline constexpr detail_elements::adaptor<N> elements{};
/// The first part of each element:
///
///     for (auto &name : ages | hs::views::keys) { ... }
inline constexpr detail_elements::adaptor<0> keys{};
/// The second part of each element.
inline constexpr detail_elements::adaptor<1> values{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

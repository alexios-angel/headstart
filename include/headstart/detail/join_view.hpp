#ifndef HEADSTART_DETAIL_JOIN_VIEW_HPP
#define HEADSTART_DETAIL_JOIN_VIEW_HPP

#include "join_parts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// All elements of the ranges in a range, one after the other: views::join.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

/// The elements of all ranges in a range, as if they were one.
template <input_range V>
  requires view<V> && input_range<range_reference_t<V>>
class join_view : public view_interface<join_view<V>> {
  template <bool Const> class iterator;
  template <bool Const> class sentinel;

  detail_join::source<V> source_{};

  template <class It>
  static constexpr const auto &outer_of(const It &it) noexcept {
    return it.at_.outer();
  }

public:
  join_view()
    requires default_initializable<V>
  = default;
  constexpr explicit join_view(V base)
      : source_{static_cast<V &&>(base), {}, {}} {}

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return source_.base;
  }
  [[nodiscard]] constexpr V base() && {
    return static_cast<V &&>(source_.base);
  }

  [[nodiscard]] constexpr auto begin() {
    if constexpr (forward_range<V>) {
      constexpr bool constant = detail_view::simple<V> && detail_join::lasts<V>;
      return iterator<constant>(source_, ranges::begin(source_.base));
    } else {
      source_.outer.make([this] { return ranges::begin(source_.base); });
      return iterator<false>(source_);
    }
  }
  [[nodiscard]] constexpr auto begin() const
    requires detail_join::can_be_constant<V>
  {
    return iterator<true>(source_, ranges::begin(source_.base));
  }
  [[nodiscard]] constexpr auto end() {
    if constexpr (detail_join::ends_alike<V>) {
      return iterator<detail_view::simple<V>>(source_,
                                              ranges::end(source_.base));
    } else {
      return sentinel<detail_view::simple<V>>(ranges::end(source_.base));
    }
  }
  [[nodiscard]] constexpr auto end() const
    requires detail_join::can_be_constant<V>
  {
    if constexpr (detail_join::ends_alike<const V>) {
      return iterator<true>(source_, ranges::end(source_.base));
    } else {
      return sentinel<true>(ranges::end(source_.base));
    }
  }
};
template <class R> explicit join_view(R &&) -> join_view<views::all_t<R>>;

template <input_range V>
  requires view<V> && input_range<range_reference_t<V>>
template <bool Const>
class join_view<V>::iterator
    : public detail_walk::stepping<
          iterator<Const>,
          common_type_t<range_difference_t<detail::maybe_const<Const, V>>,
                        range_difference_t<
                            range_reference_t<detail::maybe_const<Const, V>>>>,
          detail_join::strength<detail::maybe_const<Const, V>>,
          detail_join::old_strength<detail::maybe_const<Const, V>>> {
  using below = detail::maybe_const<Const, V>;
  using source = detail::maybe_const<Const, detail_join::source<V>>;
  using inner_iterator = iterator_t<range_reference_t<below>>;

  detail_join::inside<source, below> at_;

  friend join_view;
  friend class iterator<!Const>;

  /// Goes on to the next inner range that has an element.
  constexpr void find_row() {
    for (; !at_.is_over(); ++at_.outer()) {
      at_.enter();
      if (!at_.is_row_over()) {
        return;
      }
    }
    at_.leave();
  }

public:
  using value_type = range_value_t<range_reference_t<below>>;

  iterator() = default;
  constexpr iterator(source &from, iterator_t<below> at)
    requires forward_range<below>
      : at_(from, static_cast<iterator_t<below> &&>(at)) {
    find_row();
  }
  constexpr explicit iterator(source &from)
    requires(!forward_range<below>)
      : at_(from) {
    find_row();
  }
  constexpr iterator(iterator<!Const> other)
    requires Const && convertible_to<iterator_t<V>, iterator_t<below>> &&
             convertible_to<iterator_t<range_reference_t<V>>, inner_iterator>
      : at_(static_cast<decltype(other.at_) &&>(other.at_)) {}

  [[nodiscard]] constexpr decltype(auto) operator*() const {
    return *at_.inner();
  }
  [[nodiscard]] constexpr inner_iterator operator->() const
    requires detail_walk::has_arrow<inner_iterator> && copyable<inner_iterator>
  {
    return at_.inner();
  }

  using iterator::stepping::operator++;
  using iterator::stepping::operator--;
  constexpr iterator &operator++() {
    ++at_.inner();
    if (at_.is_row_over()) {
      ++at_.outer();
      find_row();
    }
    return *this;
  }
  constexpr iterator &operator--()
    requires(detail_join::strength<below> == detail::level::bidirectional)
  {
    if (at_.is_over()) {
      at_.enter_backwards();
    }
    while (at_.inner() == ranges::begin(at_.row())) {
      at_.enter_backwards();
    }
    --at_.inner();
    return *this;
  }

  [[nodiscard]] friend constexpr bool operator==(const iterator &a,
                                                 const iterator &b)
    requires detail_join::lasts<below> && forward_range<below> &&
             equality_comparable<inner_iterator>
  {
    return a.at_ == b.at_;
  }
  [[nodiscard]] friend constexpr decltype(auto)
  iter_move(const iterator &it) noexcept(
      noexcept(ranges::iter_move(it.at_.inner()))) {
    return ranges::iter_move(it.at_.inner());
  }
  friend constexpr void
  iter_swap(const iterator &a, const iterator &b) noexcept(
      noexcept(ranges::iter_swap(a.at_.inner(), b.at_.inner())))
    requires indirectly_swappable<inner_iterator>
  {
    ranges::iter_swap(a.at_.inner(), b.at_.inner());
  }
};

/// The end, if one of the ranges has another type for it.
template <input_range V>
  requires view<V> && input_range<range_reference_t<V>>
template <bool Const>
class join_view<V>::sentinel {
  using below = detail::maybe_const<Const, V>;
  sentinel_t<below> end_ = sentinel_t<below>();

  friend class sentinel<!Const>;

public:
  sentinel() = default;
  constexpr explicit sentinel(sentinel_t<below> end)
      : end_(static_cast<sentinel_t<below> &&>(end)) {}
  constexpr sentinel(sentinel<!Const> other)
    requires Const && convertible_to<sentinel_t<V>, sentinel_t<below>>
      : end_(static_cast<sentinel_t<V> &&>(other.end_)) {}

  template <bool Other>
    requires sentinel_for<sentinel_t<below>,
                          iterator_t<detail::maybe_const<Other, V>>>
  [[nodiscard]] constexpr bool operator==(const iterator<Other> &it) const {
    return join_view::outer_of(it) == end_;
  }
};

namespace views {
namespace detail_join {
struct adaptor : range_adaptor_closure<adaptor> {
  template <viewable_range R>
  [[nodiscard]] constexpr auto operator()(R &&range) const
      -> join_view<all_t<R>> {
    return join_view<all_t<R>>(views::all(static_cast<R &&>(range)));
  }
};
} // namespace detail_join
/// All elements of the ranges in a range:
///
///     for (char letter : words | hs::views::join) { ... }
inline constexpr detail_join::adaptor join{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

#ifndef HEADSTART_DETAIL_JOIN_WITH_VIEW_HPP
#define HEADSTART_DETAIL_JOIN_WITH_VIEW_HPP

#include "join_parts.hpp"
#include "single_view.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// All elements of the ranges in a range, with a mark between two of them:
/// views::join_with.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_join {
/// The elements of both ranges can be shown as if they were of one type.
template <class R, class Mark>
concept fits =
    common_with<range_value_t<R>, range_value_t<Mark>> &&
    common_reference_with<range_reference_t<R>, range_reference_t<Mark>> &&
    common_reference_with<range_rvalue_reference_t<R>,
                          range_rvalue_reference_t<Mark>>;
template <class R, class Mark>
using shown = common_reference_t<range_reference_t<range_reference_t<R>>,
                                 range_reference_t<Mark>>;

/// What an iterator can do that goes through the marks too.
template <class R, class Mark>
inline constexpr level strength_with = detail_walk::weaker(
    strength<R>,
    common_range<Mark> ? detail_walk::strength<Mark> : level::forward);
template <class R, class Mark>
inline constexpr level old_strength_with = detail_walk::weaker(
    old_strength<R>, !is_reference_v<shown<R, Mark>> ? level::input
                     : common_range<Mark> ? detail_walk::old_strength<Mark>
                                          : level::forward);

template <class V, class Mark>
concept can_be_constant_with =
    can_be_constant<V> && forward_range<const Mark> &&
    fits<range_reference_t<const V>, const Mark>;
} // namespace detail_join

/// The elements of all ranges in a range, as if they were one, and a mark
/// between each range and the next one.
template <input_range V, forward_range Mark>
  requires view<V> && view<Mark> && input_range<range_reference_t<V>> &&
           detail_join::fits<range_reference_t<V>, Mark>
class join_with_view : public view_interface<join_with_view<V, Mark>> {
  template <bool Const> class iterator;
  template <bool Const> class sentinel;
  struct parts : detail_join::source<V> {
    HEADSTART_NO_UNIQUE_ADDRESS Mark mark = Mark();
  };
  static constexpr bool simple =
      detail_view::simple<V> && detail_view::simple<Mark>;

  parts parts_{};

  template <class It>
  static constexpr const auto &outer_of(const It &it) noexcept {
    return it.at_.outer();
  }

public:
  join_with_view()
    requires default_initializable<V> && default_initializable<Mark>
  = default;
  constexpr explicit join_with_view(V base, Mark mark)
      : parts_{{static_cast<V &&>(base), {}, {}}, static_cast<Mark &&>(mark)} {}
  template <input_range R>
    requires constructible_from<V, views::all_t<R>> &&
             constructible_from<
                 Mark, single_view<range_value_t<range_reference_t<V>>>>
  constexpr explicit join_with_view(R &&range,
                                    range_value_t<range_reference_t<V>> mark)
      : join_with_view(
            V(views::all(static_cast<R &&>(range))),
            Mark(views::single(
                static_cast<range_value_t<range_reference_t<V>> &&>(mark)))) {}

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return parts_.base;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(parts_.base); }

  [[nodiscard]] constexpr auto begin() {
    if constexpr (forward_range<V>) {
      constexpr bool constant = simple && detail_join::lasts<V>;
      return iterator<constant>(parts_, ranges::begin(parts_.base));
    } else {
      parts_.outer.make([this] { return ranges::begin(parts_.base); });
      return iterator<false>(parts_);
    }
  }
  [[nodiscard]] constexpr auto begin() const
    requires detail_join::can_be_constant_with<V, Mark>
  {
    return iterator<true>(parts_, ranges::begin(parts_.base));
  }
  [[nodiscard]] constexpr auto end() {
    if constexpr (detail_join::ends_alike<V>) {
      return iterator<simple>(parts_, ranges::end(parts_.base));
    } else {
      return sentinel<simple>(ranges::end(parts_.base));
    }
  }
  [[nodiscard]] constexpr auto end() const
    requires detail_join::can_be_constant_with<V, Mark>
  {
    if constexpr (detail_join::ends_alike<const V>) {
      return iterator<true>(parts_, ranges::end(parts_.base));
    } else {
      return sentinel<true>(ranges::end(parts_.base));
    }
  }
};
template <class R, class Mark>
join_with_view(R &&, Mark &&)
    -> join_with_view<views::all_t<R>, views::all_t<Mark>>;
template <input_range R>
join_with_view(R &&, range_value_t<range_reference_t<R>>)
    -> join_with_view<views::all_t<R>,
                      single_view<range_value_t<range_reference_t<R>>>>;

template <input_range V, forward_range Mark>
  requires view<V> && view<Mark> && input_range<range_reference_t<V>> &&
           detail_join::fits<range_reference_t<V>, Mark>
template <bool Const>
class join_with_view<V, Mark>::iterator
    : public detail_walk::stepping<
          iterator<Const>,
          common_type_t<range_difference_t<detail::maybe_const<Const, V>>,
                        range_difference_t<
                            range_reference_t<detail::maybe_const<Const, V>>>,
                        range_difference_t<detail::maybe_const<Const, Mark>>>,
          detail_join::strength_with<detail::maybe_const<Const, V>,
                                     detail::maybe_const<Const, Mark>>,
          detail_join::old_strength_with<detail::maybe_const<Const, V>,
                                         detail::maybe_const<Const, Mark>>> {
  using below = detail::maybe_const<Const, V>;
  using mark_type = detail::maybe_const<Const, Mark>;
  using source = detail::maybe_const<Const, parts>;
  using row_type = range_reference_t<below>;
  using inner_iterator = iterator_t<row_type>;
  using mark_iterator = iterator_t<mark_type>;

  detail_join::inside<source, below> at_;
  // The mark in front of the inner range, if this is there.
  mark_iterator mark_at_ = mark_iterator();
  bool is_in_mark_ = true;

  friend join_with_view;
  friend class iterator<!Const>;

  constexpr void enter_row() {
    at_.enter();
    is_in_mark_ = false;
  }
  constexpr void enter_row_backwards() {
    at_.enter_backwards();
    is_in_mark_ = false;
  }
  constexpr void enter_mark(mark_iterator at) {
    mark_at_ = static_cast<mark_iterator &&>(at);
    is_in_mark_ = true;
  }
  /// Goes to the mark behind the inner range, if there is another range behind
  /// it. All ends are at no mark.
  constexpr bool leave_row() {
    ++at_.outer();
    if (at_.is_over()) {
      enter_mark(mark_iterator());
      return false;
    }
    enter_mark(ranges::begin(at_.source().mark));
    return true;
  }
  /// Goes on until there is an element here, or nothing more.
  constexpr void find_element() {
    while (is_in_mark_ ? mark_at_ == ranges::end(at_.source().mark)
                       : at_.is_row_over()) {
      if (is_in_mark_) {
        enter_row();
      } else if (!leave_row()) {
        return;
      }
    }
  }
  [[nodiscard]] constexpr bool has_none_before() const {
    return is_in_mark_ ? mark_at_ == ranges::begin(at_.source().mark)
                       : at_.inner() == ranges::begin(at_.row());
  }

  template <class One, class Other>
  static constexpr bool swaps_quietly = noexcept(
      ranges::iter_swap(declval<const One &>(), declval<const Other &>()));

public:
  using value_type =
      common_type_t<iter_value_t<inner_iterator>, iter_value_t<mark_iterator>>;

  iterator() = default;
  constexpr iterator(source &from, iterator_t<below> at)
    requires forward_range<below>
      : at_(from, static_cast<iterator_t<below> &&>(at)) {
    if (!at_.is_over()) {
      enter_row();
      find_element();
    }
  }
  constexpr explicit iterator(source &from)
    requires(!forward_range<below>)
      : at_(from) {
    if (!at_.is_over()) {
      enter_row();
      find_element();
    }
  }
  constexpr iterator(iterator<!Const> other)
    requires Const && convertible_to<iterator_t<V>, iterator_t<below>> &&
                 convertible_to<iterator_t<range_reference_t<V>>,
                                inner_iterator> &&
                 convertible_to<iterator_t<Mark>, mark_iterator>
      : at_(static_cast<decltype(other.at_) &&>(other.at_)),
        mark_at_(static_cast<iterator_t<Mark> &&>(other.mark_at_)),
        is_in_mark_(other.is_in_mark_) {}

  [[nodiscard]] constexpr detail_join::shown<below, mark_type>
  operator*() const {
    if (is_in_mark_) {
      return *mark_at_;
    }
    return *at_.inner();
  }

  using iterator::stepping::operator++;
  using iterator::stepping::operator--;
  constexpr iterator &operator++() {
    if (is_in_mark_) {
      ++mark_at_;
    } else {
      ++at_.inner();
    }
    find_element();
    return *this;
  }
  constexpr iterator &operator--()
    requires(detail_join::strength_with<below, mark_type> ==
             detail::level::bidirectional)
  {
    if (at_.is_over()) {
      enter_row_backwards();
    }
    while (has_none_before()) {
      if (is_in_mark_) {
        enter_row_backwards();
      } else {
        enter_mark(ranges::end(at_.source().mark));
      }
    }
    if (is_in_mark_) {
      --mark_at_;
    } else {
      --at_.inner();
    }
    return *this;
  }

  [[nodiscard]] friend constexpr bool operator==(const iterator &a,
                                                 const iterator &b)
    requires detail_join::lasts<below> && forward_range<below> &&
             equality_comparable<inner_iterator>
  {
    if (a.is_in_mark_ != b.is_in_mark_) {
      return false;
    }
    return a.is_in_mark_
               ? a.at_.outer() == b.at_.outer() && a.mark_at_ == b.mark_at_
               : a.at_ == b.at_;
  }
  [[nodiscard]] friend constexpr decltype(auto) iter_move(const iterator &it) {
    using moved = common_reference_t<iter_rvalue_reference_t<inner_iterator>,
                                     iter_rvalue_reference_t<mark_iterator>>;
    return it.is_in_mark_
               ? static_cast<moved>(ranges::iter_move(it.mark_at_))
               : static_cast<moved>(ranges::iter_move(it.at_.inner()));
  }
  friend constexpr void
  iter_swap(const iterator &a, const iterator &b) noexcept(
      swaps_quietly<inner_iterator, inner_iterator> &&
      swaps_quietly<inner_iterator, mark_iterator> &&
      swaps_quietly<mark_iterator, inner_iterator> &&
      swaps_quietly<mark_iterator, mark_iterator>)
    requires indirectly_swappable<inner_iterator, mark_iterator>
  {
    const auto swap_with = [&b](const auto &one) {
      b.is_in_mark_ ? ranges::iter_swap(one, b.mark_at_)
                    : ranges::iter_swap(one, b.at_.inner());
    };
    a.is_in_mark_ ? swap_with(a.mark_at_) : swap_with(a.at_.inner());
  }
};

/// The end, if one of the ranges has another type for it.
template <input_range V, forward_range Mark>
  requires view<V> && view<Mark> && input_range<range_reference_t<V>> &&
           detail_join::fits<range_reference_t<V>, Mark>
template <bool Const>
class join_with_view<V, Mark>::sentinel {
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
    return join_with_view::outer_of(it) == end_;
  }
};

namespace views {
namespace detail_join_with {
struct adaptor : detail_pipe::takes_argument<adaptor> {
  using detail_pipe::takes_argument<adaptor>::operator();
  template <viewable_range R, class Mark>
  [[nodiscard]] constexpr auto operator()(R &&range, Mark &&mark) const
      -> decltype(join_with_view(static_cast<R &&>(range),
                                 static_cast<Mark &&>(mark))) {
    if constexpr (ranges::range<Mark>) {
      return join_with_view(static_cast<R &&>(range),
                            static_cast<Mark &&>(mark));
    } else {
      // The mark becomes an element, such as an int from a long.
      return join_with_view(static_cast<R &&>(range),
                            static_cast<range_value_t<range_reference_t<R>>>(
                                static_cast<Mark &&>(mark)));
    }
  }
};
} // namespace detail_join_with
/// All elements of the ranges in a range, and a mark between two of them. The
/// mark is an element or a range:
///
///     words | hs::views::join_with(' ')
inline constexpr detail_join_with::adaptor join_with{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

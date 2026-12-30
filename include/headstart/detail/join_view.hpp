#ifndef HEADSTART_DETAIL_JOIN_VIEW_HPP
#define HEADSTART_DETAIL_JOIN_VIEW_HPP

#include "all_view.hpp"
#include "view_cache.hpp"
#include "view_iterator.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// All elements of the ranges in a range, one after the other: views::join.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_join {
using detail::level;

/// Whether the inner ranges are somewhere, and not only made when somebody
/// asks for them.
template <class R>
concept lasts = is_reference_v<range_reference_t<R>>;

/// What an iterator can do if it goes through both ranges. It can't go back
/// into an inner range without knowing where that ends.
template <class R>
constexpr level of_both(level outer, level inner, level otherwise) noexcept {
  if (!lasts<R>) {
    return otherwise;
  }
  return detail_walk::weaker(detail_walk::weaker(outer, inner),
                             common_range<range_reference_t<R>>
                                 ? level::bidirectional
                                 : level::forward);
}
template <class R>
inline constexpr level strength =
    detail_join::of_both<R>(detail_walk::strength<R>,
                            detail_walk::strength<range_reference_t<R>>,
                            level::input);
template <class R>
inline constexpr level old_strength =
    detail_join::of_both<R>(detail_walk::old_strength<R>,
                            detail_walk::old_strength<range_reference_t<R>>,
                            level::none);

/// Whether a constant view can be read, and as often as somebody wants.
template <class V>
concept can_be_constant = forward_range<const V> && lasts<const V> &&
                          input_range<range_reference_t<const V>>;
/// Whether the end can be an iterator, too.
template <class R>
concept ends_alike =
    forward_range<R> && lasts<R> && common_range<R> &&
    forward_range<range_reference_t<R>> && common_range<range_reference_t<R>>;

/// An iterator that goes forward needs no room to say that there is none:
/// those that are made of nothing are all equal.
template <class It> class place {
  It it_ = It();

public:
  [[nodiscard]] constexpr bool full() const noexcept { return true; }
  [[nodiscard]] constexpr It &operator*() noexcept { return it_; }
  [[nodiscard]] constexpr const It &operator*() const noexcept { return it_; }
  constexpr void make(It it) { it_ = static_cast<It &&>(it); }
  constexpr void reset() { it_ = It(); }
};
} // namespace detail_join

/// The elements of all ranges in a range, as if they were one.
template <input_range V>
  requires view<V> && input_range<range_reference_t<V>>
class join_view : public view_interface<join_view<V>> {
  template <bool Const> class iterator;
  template <bool Const> class sentinel;
  using row = range_reference_t<V>;

  HEADSTART_NO_UNIQUE_ADDRESS V base_ = V();
  // If the outer range can be read only once, its iterator is here, and all
  // iterators of the view use this one.
  HEADSTART_NO_UNIQUE_ADDRESS
  conditional_t<forward_range<V>, detail_view::not_cached<0>,
                detail_view::cached<iterator_t<V>>>
      outer_{};
  // If the inner ranges don't last, the one that is read now is here.
  HEADSTART_NO_UNIQUE_ADDRESS
  conditional_t<detail_join::lasts<V>, detail_view::not_cached<1>,
                detail_view::cached<remove_cv_t<row>>>
      row_{};

  template <class It>
  static constexpr const auto &outer_of(const It &it) noexcept {
    return it.outer();
  }

public:
  join_view()
    requires default_initializable<V>
  = default;
  constexpr explicit join_view(V base) : base_(static_cast<V &&>(base)) {}

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }

  [[nodiscard]] constexpr auto begin() {
    if constexpr (forward_range<V>) {
      constexpr bool constant = detail_view::simple<V> && detail_join::lasts<V>;
      return iterator<constant>(*this, ranges::begin(base_));
    } else {
      outer_.make([this] { return ranges::begin(base_); });
      return iterator<false>(*this);
    }
  }
  [[nodiscard]] constexpr auto begin() const
    requires detail_join::can_be_constant<V>
  {
    return iterator<true>(*this, ranges::begin(base_));
  }
  [[nodiscard]] constexpr auto end() {
    if constexpr (detail_join::ends_alike<V>) {
      return iterator<detail_view::simple<V>>(*this, ranges::end(base_));
    } else {
      return sentinel<detail_view::simple<V>>(ranges::end(base_));
    }
  }
  [[nodiscard]] constexpr auto end() const
    requires detail_join::can_be_constant<V>
  {
    if constexpr (detail_join::ends_alike<const V>) {
      return iterator<true>(*this, ranges::end(base_));
    } else {
      return sentinel<true>(ranges::end(base_));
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
  using parent = detail::maybe_const<Const, join_view>;
  using below = detail::maybe_const<Const, V>;
  using row_type = range_reference_t<below>;
  using inner_iterator = iterator_t<row_type>;

  HEADSTART_NO_UNIQUE_ADDRESS
  conditional_t<forward_range<below>, iterator_t<below>,
                detail_view::not_cached<0>>
      outer_{};
  conditional_t<forward_iterator<inner_iterator>,
                detail_join::place<inner_iterator>,
                detail::copied_slot<inner_iterator>>
      inner_{};
  parent *parent_ = nullptr;

  friend join_view;
  friend class iterator<!Const>;

  [[nodiscard]] constexpr iterator_t<below> &outer() noexcept {
    if constexpr (forward_range<below>) {
      return outer_;
    } else {
      return *parent_->outer_;
    }
  }
  [[nodiscard]] constexpr const iterator_t<below> &outer() const noexcept {
    if constexpr (forward_range<below>) {
      return outer_;
    } else {
      return *parent_->outer_;
    }
  }
  /// The inner range that this is in.
  [[nodiscard]] constexpr auto &row() const {
    if constexpr (detail_join::lasts<below>) {
      auto &&found = *outer();
      return found;
    } else {
      return *parent_->row_;
    }
  }
  /// Goes to the beginning of an inner range, and says whether it has an
  /// element.
  constexpr bool enter() {
    if constexpr (!detail_join::lasts<below>) {
      parent_->row_.make([this]() -> row_type { return *outer(); });
    }
    auto &found = row();
    inner_.make(ranges::begin(found));
    return *inner_ != ranges::end(found);
  }
  /// Goes on to the next inner range that has an element.
  constexpr void find_row() {
    for (; outer() != ranges::end(parent_->base_); ++outer()) {
      if (enter()) {
        return;
      }
    }
    if constexpr (detail_join::lasts<below>) {
      inner_.reset();
    }
  }
  /// Goes to the end of the inner range before this one.
  constexpr void enter_backwards() {
    --outer_;
    inner_.make(ranges::end(row()));
  }

public:
  using value_type = range_value_t<row_type>;

  iterator() = default;
  constexpr iterator(parent &view, iterator_t<below> at)
    requires forward_range<below>
      : outer_(static_cast<iterator_t<below> &&>(at)),
        parent_(__builtin_addressof(view)) {
    find_row();
  }
  constexpr explicit iterator(parent &view)
    requires(!forward_range<below>)
      : parent_(__builtin_addressof(view)) {
    find_row();
  }
  constexpr iterator(iterator<!Const> other)
    requires Const && convertible_to<iterator_t<V>, iterator_t<below>> &&
                 convertible_to<iterator_t<range_reference_t<V>>,
                                inner_iterator>
      : outer_(static_cast<iterator_t<V> &&>(other.outer_)),
        parent_(other.parent_) {
    if (other.inner_.full()) {
      inner_.make(
          static_cast<iterator_t<range_reference_t<V>> &&>(*other.inner_));
    }
  }

  [[nodiscard]] constexpr decltype(auto) operator*() const { return **inner_; }
  [[nodiscard]] constexpr inner_iterator operator->() const
    requires detail_walk::has_arrow<inner_iterator> && copyable<inner_iterator>
  {
    return *inner_;
  }

  using iterator::stepping::operator++;
  using iterator::stepping::operator--;
  constexpr iterator &operator++() {
    if (++*inner_ == ranges::end(row())) {
      ++outer();
      find_row();
    }
    return *this;
  }
  constexpr iterator &operator--()
    requires(detail_join::strength<below> == detail::level::bidirectional)
  {
    if (outer_ == ranges::end(parent_->base_)) {
      enter_backwards();
    }
    while (*inner_ == ranges::begin(row())) {
      enter_backwards();
    }
    --*inner_;
    return *this;
  }

  [[nodiscard]] friend constexpr bool operator==(const iterator &a,
                                                 const iterator &b)
    requires detail_join::lasts<below> && forward_range<below> &&
             equality_comparable<inner_iterator>
  {
    return a.outer_ == b.outer_ && a.inner_.full() == b.inner_.full() &&
           (!a.inner_.full() || *a.inner_ == *b.inner_);
  }
  [[nodiscard]] friend constexpr decltype(auto) iter_move(
      const iterator &it) noexcept(noexcept(ranges::iter_move(*it.inner_))) {
    return ranges::iter_move(*it.inner_);
  }
  friend constexpr void
  iter_swap(const iterator &a,
            const iterator &b) noexcept(noexcept(ranges::iter_swap(*a.inner_,
                                                                   *b.inner_)))
    requires indirectly_swappable<inner_iterator>
  {
    ranges::iter_swap(*a.inner_, *b.inner_);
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

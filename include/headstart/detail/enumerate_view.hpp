#ifndef HEADSTART_DETAIL_ENUMERATE_VIEW_HPP
#define HEADSTART_DETAIL_ENUMERATE_VIEW_HPP

#include "all_view.hpp"
#include "range_steps.hpp"
#include "tuple_common.hpp"
#include "view_iterator.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Each element with its number: views::enumerate.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_enumerate {
/// A tuple can take what the iterators give.
template <class R>
concept gives_movable =
    input_range<R> && move_constructible<range_reference_t<R>> &&
    move_constructible<range_rvalue_reference_t<R>>;
template <class R>
concept ends_alike = forward_range<R> && common_range<R> && sized_range<R>;
} // namespace detail_enumerate

/// Each element of a range, and in front of it how many came before.
template <view V>
  requires detail_enumerate::gives_movable<V>
class enumerate_view : public view_interface<enumerate_view<V>> {
  template <bool Const> class iterator;
  template <bool Const>
  using sentinel =
      detail_walk::end_along<iterator<Const>, iterator<!Const>, Const,
                             sentinel_t<detail::maybe_const<Const, V>>>;

  HEADSTART_NO_UNIQUE_ADDRESS V base_ = V();

  template <bool Const, class R> static constexpr auto end_of(R &base) {
    if constexpr (detail_enumerate::ends_alike<R>) {
      return iterator<Const>(ranges::end(base), ranges::distance(base));
    } else {
      return sentinel<Const>(ranges::end(base));
    }
  }

public:
  enumerate_view()
    requires default_initializable<V>
  = default;
  constexpr explicit enumerate_view(V base) : base_(static_cast<V &&>(base)) {}

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }

  [[nodiscard]] constexpr auto begin()
    requires(!detail_view::simple<V>)
  {
    return iterator<false>(ranges::begin(base_), 0);
  }
  [[nodiscard]] constexpr auto begin() const
    requires detail_enumerate::gives_movable<const V>
  {
    return iterator<true>(ranges::begin(base_), 0);
  }
  [[nodiscard]] constexpr auto end()
    requires(!detail_view::simple<V>)
  {
    return enumerate_view::end_of<false>(base_);
  }
  [[nodiscard]] constexpr auto end() const
    requires detail_enumerate::gives_movable<const V>
  {
    return enumerate_view::end_of<true>(base_);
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
template <class R> enumerate_view(R &&) -> enumerate_view<views::all_t<R>>;
template <class V>
inline constexpr bool enable_borrowed_range<enumerate_view<V>> =
    enable_borrowed_range<V>;

template <view V>
  requires detail_enumerate::gives_movable<V>
template <bool Const>
class enumerate_view<V>::iterator
    : public detail_walk::stepping<
          iterator<Const>, range_difference_t<detail::maybe_const<Const, V>>,
          detail_walk::strength<detail::maybe_const<Const, V>>,
          detail::level::input> {
  using below = detail::maybe_const<Const, V>;
  using place = iterator_t<below>;
  using distance = range_difference_t<below>;
  using shown = tuple<distance, range_reference_t<below>>;

  place current_ = place();
  distance at_ = 0;

  friend enumerate_view;
  friend class iterator<!Const>;
  constexpr iterator(place current, distance at)
      : current_(static_cast<place &&>(current)), at_(at) {}

public:
  using value_type = tuple<distance, range_value_t<below>>;

  iterator()
    requires default_initializable<place>
  = default;
  constexpr iterator(iterator<!Const> other)
    requires Const && convertible_to<iterator_t<V>, place>
      : current_(static_cast<iterator_t<V> &&>(other.current_)),
        at_(other.at_) {}

  [[nodiscard]] constexpr const place &base() const & noexcept {
    return current_;
  }
  [[nodiscard]] constexpr place base() && {
    return static_cast<place &&>(current_);
  }
  /// The number of the element.
  [[nodiscard]] constexpr distance index() const noexcept { return at_; }

  [[nodiscard]] constexpr auto operator*() const {
    return shown(at_, *current_);
  }
  [[nodiscard]] constexpr auto operator[](distance n) const
    requires random_access_range<below>
  {
    return shown(static_cast<distance>(at_ + n), current_[n]);
  }

  using iterator::stepping::operator++;
  using iterator::stepping::operator--;
  constexpr iterator &operator++() {
    ++current_;
    ++at_;
    return *this;
  }
  constexpr iterator &operator--()
    requires bidirectional_range<below>
  {
    --current_;
    --at_;
    return *this;
  }
  constexpr iterator &operator+=(distance n)
    requires random_access_range<below>
  {
    current_ += n;
    at_ = static_cast<distance>(at_ + n);
    return *this;
  }
  constexpr iterator &operator-=(distance n)
    requires random_access_range<below>
  {
    current_ -= n;
    at_ = static_cast<distance>(at_ - n);
    return *this;
  }

  // The number says all, so these work for any range. It is negative in a place
  // that is too far for a distance, so they count without a sign.
  [[nodiscard]] friend constexpr bool operator==(const iterator &a,
                                                 const iterator &b) noexcept {
    return a.at_ == b.at_;
  }
  [[nodiscard]] friend constexpr bool operator<(const iterator &a,
                                                const iterator &b) noexcept {
    return detail::as_length(a.at_) < detail::as_length(b.at_);
  }
#if HEADSTART_SPACESHIP
  template <same_as<iterator> It>
  [[nodiscard]] friend constexpr auto operator<=>(const It &a,
                                                  const It &b) noexcept
      -> detail::three_way_of<iter_difference_t<It>, iter_difference_t<It>> {
    return detail::as_length(a.index()) <=> detail::as_length(b.index());
  }
#endif
  [[nodiscard]] friend constexpr distance
  operator-(const iterator &a, const iterator &b) noexcept {
    return static_cast<distance>(detail::as_length(a.at_) -
                                 detail::as_length(b.at_));
  }

  [[nodiscard]] friend constexpr auto iter_move(const iterator &it) noexcept(
      noexcept(ranges::iter_move(it.current_)) &&
      is_nothrow_move_constructible_v<range_rvalue_reference_t<below>>) {
    return tuple<distance, range_rvalue_reference_t<below>>(
        it.at_, ranges::iter_move(it.current_));
  }
};

namespace views {
namespace detail_enumerate {
struct adaptor : range_adaptor_closure<adaptor> {
  template <viewable_range R>
    requires ranges::detail_enumerate::gives_movable<all_t<R>>
  [[nodiscard]] constexpr auto operator()(R &&range) const {
    return enumerate_view<all_t<R>>(views::all(static_cast<R &&>(range)));
  }
};
} // namespace detail_enumerate
/// Each element with its number, beginning with 0:
///
///     for (auto [n, name] : names | hs::views::enumerate) { ... }
inline constexpr detail_enumerate::adaptor enumerate{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

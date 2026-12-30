#ifndef HEADSTART_DETAIL_STRIDE_VIEW_HPP
#define HEADSTART_DETAIL_STRIDE_VIEW_HPP

#include "all_view.hpp"
#include "view_iterator.hpp"
#include "wide_steps.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Every second element of a range, or every third: views::stride.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

/// The first element of a range, and each one that is so many further on.
template <input_range V>
  requires view<V>
class stride_view : public view_interface<stride_view<V>> {
  template <bool Const> class iterator;

  HEADSTART_NO_UNIQUE_ADDRESS V base_;
  range_difference_t<V> width_;

public:
  constexpr explicit stride_view(V base, range_difference_t<V> width)
      : base_(static_cast<V &&>(base)), width_(width) {
    HEADSTART_EXPECT(width > 0, "views::stride needs steps of one or more");
  }

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }
  [[nodiscard]] constexpr range_difference_t<V> stride() const noexcept {
    return width_;
  }

  [[nodiscard]] constexpr auto begin()
    requires(!detail_view::simple<V>)
  {
    return iterator<false>::begin_of(base_, width_);
  }
  [[nodiscard]] constexpr auto begin() const
    requires range<const V>
  {
    return iterator<true>::begin_of(base_, width_);
  }
  [[nodiscard]] constexpr auto end()
    requires(!detail_view::simple<V>)
  {
    return iterator<false>::end_of(base_, width_);
  }
  [[nodiscard]] constexpr auto end() const
    requires range<const V>
  {
    return iterator<true>::end_of(base_, width_);
  }

  [[nodiscard]] constexpr auto size()
    requires sized_range<V>
  {
    return detail_walk::size_in_steps(base_, width_);
  }
  [[nodiscard]] constexpr auto size() const
    requires sized_range<const V>
  {
    return detail_walk::size_in_steps(base_, width_);
  }
};
template <class R>
stride_view(R &&, range_difference_t<R>) -> stride_view<views::all_t<R>>;
template <class V>
inline constexpr bool enable_borrowed_range<stride_view<V>> =
    enable_borrowed_range<V>;

template <input_range V>
  requires view<V>
template <bool Const>
class stride_view<V>::iterator
    : public detail_walk::wide<
          iterator<Const>, detail::maybe_const<Const, V>,
          detail_walk::strength<detail::maybe_const<Const, V>>,
          detail_walk::old_strength<detail::maybe_const<Const, V>>> {
  using below = detail::maybe_const<Const, V>;
  using place = iterator_t<below>;
  using distance = range_difference_t<below>;
  using above = typename iterator::wide;

  friend above;
  friend stride_view;
  friend class iterator<!Const>;

  constexpr iterator(place at, sentinel_t<below> stop, distance step,
                     distance beyond)
      : above(static_cast<place &&>(at),
              static_cast<sentinel_t<below> &&>(stop), step, beyond) {}

public:
  using value_type = range_value_t<below>;

  iterator()
    requires default_initializable<place>
  = default;
  constexpr iterator(iterator<!Const> other)
    requires Const && convertible_to<iterator_t<V>, place> &&
             convertible_to<sentinel_t<V>, sentinel_t<below>>
      : above(static_cast<iterator_t<V> &&>(other.current),
              static_cast<sentinel_t<V> &&>(other.last), other.width,
              other.missing) {}

  [[nodiscard]] constexpr decltype(auto) operator*() const {
    return *this->current;
  }
  [[nodiscard]] constexpr decltype(auto) operator[](distance n) const
    requires random_access_range<below>
  {
    return *(*this + n);
  }

  [[nodiscard]] friend constexpr decltype(auto) iter_move(
      const iterator &it) noexcept(noexcept(ranges::iter_move(it.current))) {
    return ranges::iter_move(it.current);
  }
  friend constexpr void
  iter_swap(const iterator &a,
            const iterator &b) noexcept(noexcept(ranges::iter_swap(a.current,
                                                                   b.current)))
    requires indirectly_swappable<place>
  {
    ranges::iter_swap(a.current, b.current);
  }
};

namespace views {
namespace detail_stride {
struct adaptor : detail_pipe::takes_argument<adaptor> {
  using detail_pipe::takes_argument<adaptor>::operator();
  template <viewable_range R, convertible_to<range_difference_t<R>> N>
    requires input_range<R>
  [[nodiscard]] constexpr auto operator()(R &&range, N &&width) const {
    return stride_view<all_t<R>>(
        views::all(static_cast<R &&>(range)),
        static_cast<range_difference_t<R>>(static_cast<N &&>(width)));
  }
};
} // namespace detail_stride
/// The first element, and each one that is so many further on:
///
///     hs::views::iota(1, 10) | hs::views::stride(4) // 1, 5, 9
inline constexpr detail_stride::adaptor stride{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

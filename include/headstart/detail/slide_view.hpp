#ifndef HEADSTART_DETAIL_SLIDE_VIEW_HPP
#define HEADSTART_DETAIL_SLIDE_VIEW_HPP

#include "all_view.hpp"
#include "counted_view.hpp"
#include "range_steps.hpp"
#include "remembered.hpp"
#include "view_iterator.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Each element together with the ones behind it: views::slide.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_slide {
/// The view has both of its ends at once.
template <class V>
concept jumps = random_access_range<V> && sized_range<V>;
/// It finds its end by going back from the end of the range.
template <class V>
concept goes_back = !jumps<V> && bidirectional_range<V> && common_range<V>;
/// It can't know its end. So an iterator goes in front, in the last element of
/// the part, and stops when there is none.
template <class V>
concept looks_ahead = !jumps<V> && !goes_back<V>;
} // namespace detail_slide

/// All parts of a range that have so many elements, one element apart. There is
/// none if the range is shorter.
template <forward_range V>
  requires view<V>
class slide_view : public view_interface<slide_view<V>> {
  template <bool Const> class iterator;
  class sentinel;
  using distance = range_difference_t<V>;
  static constexpr bool simple =
      detail_view::simple<V> && detail_slide::jumps<const V>;

  HEADSTART_NO_UNIQUE_ADDRESS V base_;
  distance width_;
  // The place that has to be looked for: the end, or the last element of the
  // first part.
  HEADSTART_NO_UNIQUE_ADDRESS
  conditional_t<detail_slide::jumps<V>, detail_view::not_remembered,
                detail_view::remembered<iterator_t<V>>>
      found_{};

  template <class R>
  static constexpr auto size_of(R &base, range_difference_t<R> width) {
    using number = detail::unsigned_of<range_difference_t<R>>;
    const auto all = static_cast<number>(ranges::distance(base));
    const auto part = static_cast<number>(width);
    return static_cast<number>(all < part ? 0 : all - part + 1);
  }

public:
  constexpr explicit slide_view(V base, range_difference_t<V> width)
      : base_(static_cast<V &&>(base)), width_(width) {
    HEADSTART_EXPECT(width > 0, "views::slide needs parts of one or more");
  }

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }

  [[nodiscard]] constexpr auto begin()
    requires(!simple)
  {
    if constexpr (detail_slide::looks_ahead<V>) {
      return iterator<false>(found_.get([this] {
        return ranges::next(ranges::begin(base_), width_ - 1,
                            ranges::end(base_));
      }),
                             width_, ranges::begin(base_));
    } else {
      return iterator<false>(ranges::begin(base_), width_);
    }
  }
  [[nodiscard]] constexpr auto begin() const
    requires detail_slide::jumps<const V>
  {
    return iterator<true>(ranges::begin(base_), width_);
  }
  [[nodiscard]] constexpr auto end()
    requires(!simple)
  {
    if constexpr (detail_slide::jumps<V>) {
      return begin() + static_cast<distance>(size());
    } else if constexpr (detail_slide::goes_back<V>) {
      return iterator<false>(found_.get([this] {
        return ranges::prev(ranges::end(base_), width_ - 1,
                            ranges::begin(base_));
      }),
                             width_);
    } else if constexpr (common_range<V>) {
      return iterator<false>(ranges::end(base_), width_, ranges::end(base_));
    } else {
      return sentinel(ranges::end(base_));
    }
  }
  [[nodiscard]] constexpr auto end() const
    requires detail_slide::jumps<const V>
  {
    return begin() + static_cast<range_difference_t<const V>>(size());
  }

  [[nodiscard]] constexpr auto size()
    requires sized_range<V>
  {
    return size_of(base_, width_);
  }
  [[nodiscard]] constexpr auto size() const
    requires sized_range<const V>
  {
    return size_of(base_, width_);
  }
};
template <class R>
slide_view(R &&, range_difference_t<R>) -> slide_view<views::all_t<R>>;
template <class V>
inline constexpr bool enable_borrowed_range<slide_view<V>> =
    enable_borrowed_range<V>;

/// It has the place inside that tells two parts apart: the first element, or
/// the last one if it looks ahead.
template <forward_range V>
  requires view<V>
template <bool Const>
class slide_view<V>::iterator
    : public detail_walk::along<
          iterator<Const>, iterator_t<detail::maybe_const<Const, V>>,
          detail_walk::strength<detail::maybe_const<Const, V>>,
          detail::level::input> {
  using below = detail::maybe_const<Const, V>;
  using place = iterator_t<below>;
  using distance = range_difference_t<below>;
  using above = typename iterator::along;
  static constexpr bool looks_ahead = detail_slide::looks_ahead<below>;

  distance width_ = 0;
  HEADSTART_NO_UNIQUE_ADDRESS
  conditional_t<looks_ahead, place, detail_view::not_remembered> first_{};

  friend slide_view;
  friend class iterator<!Const>;

  constexpr iterator(place at, distance width)
      : above(static_cast<place &&>(at)), width_(width) {}
  constexpr iterator(place at, distance width, place first)
      : above(static_cast<place &&>(at)), width_(width),
        first_(static_cast<place &&>(first)) {}

  [[nodiscard]] constexpr const place &first() const {
    if constexpr (looks_ahead) {
      return first_;
    } else {
      return this->current;
    }
  }

public:
  using value_type =
      decltype(views::counted(declval<place>(), declval<distance>()));

  iterator() = default;
  constexpr iterator(iterator<!Const> other)
    requires Const && convertible_to<iterator_t<V>, place>
      : above(static_cast<iterator_t<V> &&>(other.current)),
        width_(other.width_) {}

  [[nodiscard]] constexpr value_type operator*() const {
    return views::counted(first(), width_);
  }
  [[nodiscard]] constexpr value_type operator[](distance n) const
    requires random_access_range<below>
  {
    return views::counted(first() + n, width_);
  }

  using iterator::stepping::operator++;
  using iterator::stepping::operator--;
  constexpr iterator &operator++() {
    if constexpr (looks_ahead) {
      ++first_;
    }
    return above::operator++();
  }
  constexpr iterator &operator--()
    requires bidirectional_range<below>
  {
    if constexpr (looks_ahead) {
      --first_;
    }
    return above::operator--();
  }
  constexpr iterator &operator+=(distance n)
    requires random_access_range<below>
  {
    if constexpr (looks_ahead) {
      first_ += n;
    }
    return above::operator+=(n);
  }
  constexpr iterator &operator-=(distance n)
    requires random_access_range<below>
  {
    return *this += -n;
  }
};

template <forward_range V>
  requires view<V>
class slide_view<V>::sentinel {
  sentinel_t<V> end_ = sentinel_t<V>();

  friend slide_view;
  constexpr explicit sentinel(sentinel_t<V> stop)
      : end_(static_cast<sentinel_t<V> &&>(stop)) {}

public:
  sentinel() = default;

  [[nodiscard]] friend constexpr bool operator==(const iterator<false> &it,
                                                 const sentinel &stop) {
    return it.base() == stop.end_;
  }
  [[nodiscard]] friend constexpr distance operator-(const iterator<false> &it,
                                                    const sentinel &stop)
    requires sized_sentinel_for<sentinel_t<V>, iterator_t<V>>
  {
    return it.base() - stop.end_;
  }
  [[nodiscard]] friend constexpr distance operator-(const sentinel &stop,
                                                    const iterator<false> &it)
    requires sized_sentinel_for<sentinel_t<V>, iterator_t<V>>
  {
    return stop.end_ - it.base();
  }
};

namespace views {
namespace detail_slide {
struct adaptor : detail_pipe::takes_argument<adaptor> {
  using detail_pipe::takes_argument<adaptor>::operator();
  template <viewable_range R, convertible_to<range_difference_t<R>> N>
    requires forward_range<R>
  [[nodiscard]] constexpr auto operator()(R &&range, N &&width) const {
    return slide_view<all_t<R>>(
        views::all(static_cast<R &&>(range)),
        static_cast<range_difference_t<R>>(static_cast<N &&>(width)));
  }
};
} // namespace detail_slide
/// Each element together with the ones behind it, so many in all:
///
///     hs::views::iota(1, 5) | hs::views::slide(2) // {1, 2}, {2, 3}, {3, 4}
inline constexpr detail_slide::adaptor slide{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

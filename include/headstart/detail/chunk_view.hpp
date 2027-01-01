#ifndef HEADSTART_DETAIL_CHUNK_VIEW_HPP
#define HEADSTART_DETAIL_CHUNK_VIEW_HPP

#include "all_view.hpp"
#include "take_view.hpp"
#include "view_cache.hpp"
#include "view_iterator.hpp"
#include "wide_steps.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Parts with so many elements each: views::chunk.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

// Names for what each form takes. clang 11 and 12 end with a fault of their own
// when they compare the concepts themselves to find the narrower form.
namespace detail_chunk {
template <class V> inline constexpr bool can_read = input_range<V> && view<V>;
template <class V> inline constexpr bool can_reread = false;
template <forward_range V> inline constexpr bool can_reread<V> = true;
template <class V>
concept source = can_read<V>;
} // namespace detail_chunk

/// Cuts a range into parts of the same size. The last one may be smaller.
///
/// This one is for a range that is read once. All its iterators share one
/// place, so a part is gone as soon as the next one begins.
template <detail_chunk::source V>
class chunk_view : public view_interface<chunk_view<V>> {
  class iterator;
  class part;
  class part_iterator;
  using distance = range_difference_t<V>;
  static constexpr bool knows_end =
      sized_sentinel_for<sentinel_t<V>, iterator_t<V>>;

  HEADSTART_NO_UNIQUE_ADDRESS V base_;
  distance width_;
  // How many elements the present part still has, if the range has as many.
  distance rest_ = 0;
  detail_view::cached<iterator_t<V>> place_{};

  constexpr bool is_at_end() { return *place_ == ranges::end(base_); }
  constexpr distance to_end() { return ranges::end(base_) - *place_; }

public:
  constexpr explicit chunk_view(V base, range_difference_t<V> width)
      : base_(static_cast<V &&>(base)), width_(width) {
    HEADSTART_EXPECT(width > 0, "views::chunk needs parts of one or more");
  }

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }

  [[nodiscard]] constexpr iterator begin() {
    place_.make([this] { return ranges::begin(base_); });
    rest_ = width_;
    return iterator(*this);
  }
  [[nodiscard]] constexpr default_sentinel_t end() const noexcept {
    return default_sentinel;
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
chunk_view(R &&, range_difference_t<R>) -> chunk_view<views::all_t<R>>;

template <detail_chunk::source V>
class chunk_view<V>::iterator
    : public detail_walk::stepping<iterator, range_difference_t<V>,
                                   detail::level::input, detail::level::none> {
  chunk_view *parent_;

  friend chunk_view;
  constexpr explicit iterator(chunk_view &from)
      : parent_(__builtin_addressof(from)) {}

  // Whoever has read the last part is still in it.
  [[nodiscard]] constexpr bool is_over() const {
    return parent_->rest_ != 0 && parent_->is_at_end();
  }
  [[nodiscard]] constexpr distance count_parts() const {
    const distance all = parent_->to_end();
    if (all < parent_->rest_) {
      return all == 0 ? 0 : 1;
    }
    const auto others = static_cast<distance>(all - parent_->rest_);
    return detail_walk::steps_for(others, parent_->width_) + 1;
  }

public:
  using value_type = part;

  iterator(iterator &&) = default;
  iterator &operator=(iterator &&) = default;

  [[nodiscard]] constexpr value_type operator*() const {
    return value_type(*parent_);
  }

  using iterator::stepping::operator++;
  constexpr iterator &operator++() {
    ranges::advance(*parent_->place_, parent_->rest_,
                    ranges::end(parent_->base_));
    parent_->rest_ = parent_->width_;
    return *this;
  }

  [[nodiscard]] friend constexpr bool operator==(const iterator &it,
                                                 default_sentinel_t) {
    return it.is_over();
  }
  [[nodiscard]] friend constexpr distance operator-(default_sentinel_t,
                                                    const iterator &it)
    requires knows_end
  {
    return it.count_parts();
  }
  [[nodiscard]] friend constexpr distance operator-(const iterator &it,
                                                    default_sentinel_t stop)
    requires knows_end
  {
    return -(stop - it);
  }
};

/// The part that the iterator of the view is in.
template <detail_chunk::source V>
class chunk_view<V>::part : public view_interface<part> {
  chunk_view *parent_;

  friend iterator;
  constexpr explicit part(chunk_view &from)
      : parent_(__builtin_addressof(from)) {}

public:
  [[nodiscard]] constexpr part_iterator begin() const noexcept {
    return part_iterator(*parent_);
  }
  [[nodiscard]] constexpr default_sentinel_t end() const noexcept {
    return default_sentinel;
  }
  [[nodiscard]] constexpr auto size() const
    requires knows_end
  {
    return static_cast<detail::unsigned_of<distance>>(end() - begin());
  }
};

template <detail_chunk::source V>
class chunk_view<V>::part_iterator
    : public detail_walk::stepping<part_iterator, range_difference_t<V>,
                                   detail::level::input, detail::level::none> {
  chunk_view *parent_;

  friend part;
  constexpr explicit part_iterator(chunk_view &from) noexcept
      : parent_(__builtin_addressof(from)) {}

  [[nodiscard]] constexpr bool is_over() const { return parent_->rest_ == 0; }
  [[nodiscard]] constexpr distance count_rest() const {
    const distance all = parent_->to_end();
    return all < parent_->rest_ ? all : parent_->rest_;
  }

public:
  using value_type = range_value_t<V>;

  part_iterator(part_iterator &&) = default;
  part_iterator &operator=(part_iterator &&) = default;

  [[nodiscard]] constexpr const iterator_t<V> &base() const & {
    return *parent_->place_;
  }
  [[nodiscard]] constexpr range_reference_t<V> operator*() const {
    return *base();
  }

  using part_iterator::stepping::operator++;
  constexpr part_iterator &operator++() {
    ++*parent_->place_;
    parent_->rest_ = parent_->is_at_end() ? 0 : parent_->rest_ - 1;
    return *this;
  }

  [[nodiscard]] friend constexpr bool operator==(const part_iterator &it,
                                                 default_sentinel_t) {
    return it.is_over();
  }
  [[nodiscard]] friend constexpr distance operator-(default_sentinel_t,
                                                    const part_iterator &it)
    requires knows_end
  {
    return it.count_rest();
  }
  [[nodiscard]] friend constexpr distance operator-(const part_iterator &it,
                                                    default_sentinel_t stop)
    requires knows_end
  {
    return -(stop - it);
  }
  [[nodiscard]] friend constexpr range_rvalue_reference_t<V>
  iter_move(const part_iterator &it) noexcept(
      noexcept(ranges::iter_move(it.base()))) {
    return ranges::iter_move(it.base());
  }
  friend constexpr void
  iter_swap(const part_iterator &a, const part_iterator &b) noexcept(
      noexcept(ranges::iter_swap(a.base(), b.base())))
    requires indirectly_swappable<iterator_t<V>>
  {
    ranges::iter_swap(a.base(), b.base());
  }
};

/// The same for a range that can be read again: each part is a view of its
/// own, and stays.
template <detail_chunk::source V>
  requires detail_chunk::can_reread<V>
class chunk_view<V> : public view_interface<chunk_view<V>> {
  // It is defined here, because clang 14 can't do that outside of a class that
  // stands for some types only.
  template <bool Const>
  class iterator : public detail_walk::wide<
                       iterator<Const>, detail::maybe_const<Const, V>,
                       detail_walk::strength<detail::maybe_const<Const, V>>,
                       detail::level::input> {
    using below = detail::maybe_const<Const, V>;
    using place = iterator_t<below>;
    using distance = range_difference_t<below>;
    using above = typename iterator::wide;

    friend above;
    friend chunk_view;
    friend class iterator<!Const>;

    constexpr iterator(place at, sentinel_t<below> stop, distance step,
                       distance beyond)
        : above(static_cast<place &&>(at),
                static_cast<sentinel_t<below> &&>(stop), step, beyond) {}

  public:
    using value_type = decltype(views::take(
        subrange(declval<place>(), declval<sentinel_t<below>>()),
        declval<distance>()));

    iterator() = default;
    constexpr iterator(iterator<!Const> other)
      requires Const && convertible_to<iterator_t<V>, place> &&
               convertible_to<sentinel_t<V>, sentinel_t<below>>
        : above(static_cast<iterator_t<V> &&>(other.current),
                static_cast<sentinel_t<V> &&>(other.last), other.width,
                other.missing) {}

    [[nodiscard]] constexpr place base() const { return this->current; }

    [[nodiscard]] constexpr value_type operator*() const {
      return views::take(subrange(this->current, this->last), this->width);
    }
    [[nodiscard]] constexpr value_type operator[](distance n) const
      requires random_access_range<below>
    {
      return *(*this + n);
    }
  };

  HEADSTART_NO_UNIQUE_ADDRESS V base_;
  range_difference_t<V> width_;

public:
  constexpr explicit chunk_view(V base, range_difference_t<V> width)
      : base_(static_cast<V &&>(base)), width_(width) {
    HEADSTART_EXPECT(width > 0, "views::chunk needs parts of one or more");
  }

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }

  [[nodiscard]] constexpr auto begin()
    requires(!detail_view::simple<V>)
  {
    return iterator<false>::begin_of(base_, width_);
  }
  [[nodiscard]] constexpr auto begin() const
    requires forward_range<const V>
  {
    return iterator<true>::begin_of(base_, width_);
  }
  [[nodiscard]] constexpr auto end()
    requires(!detail_view::simple<V>)
  {
    return iterator<false>::end_of(base_, width_);
  }
  [[nodiscard]] constexpr auto end() const
    requires forward_range<const V>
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
template <class V>
inline constexpr bool enable_borrowed_range<chunk_view<V>> =
    forward_range<V> && enable_borrowed_range<V>;

namespace views {
namespace detail_chunk {
struct adaptor : detail_pipe::takes_argument<adaptor> {
  using detail_pipe::takes_argument<adaptor>::operator();
  template <viewable_range R, convertible_to<range_difference_t<R>> N>
    requires input_range<R>
  [[nodiscard]] constexpr auto operator()(R &&range, N &&width) const {
    return chunk_view<all_t<R>>(
        views::all(static_cast<R &&>(range)),
        static_cast<range_difference_t<R>>(static_cast<N &&>(width)));
  }
};
} // namespace detail_chunk
/// Parts of so many elements, for example the lines of a table:
///
///     for (auto line : cells | hs::views::chunk(8)) { ... }
inline constexpr detail_chunk::adaptor chunk{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

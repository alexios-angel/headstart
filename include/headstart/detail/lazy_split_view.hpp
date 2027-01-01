#ifndef HEADSTART_DETAIL_LAZY_SPLIT_VIEW_HPP
#define HEADSTART_DETAIL_LAZY_SPLIT_VIEW_HPP

#include "sentinels.hpp"
#include "split_view.hpp"
#include "view_cache.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The parts of a range that may be read only once: views::lazy_split.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_lazy_split {
/// Whether the type of a mark says that it has one element at most. A longer
/// one can't be found in a range that is read only once.
template <class Mark>
concept tiny = sized_range<Mark> && requires {
  typename bool_constant<(remove_reference_t<Mark>::size() <= 1)>;
} && (remove_reference_t<Mark>::size() <= 1);

/// Whether a mark that isn't empty begins at a place before the end.
template <class It, class S, class Mark>
constexpr bool begins_at(const It &place, const S &last, Mark &mark) {
  auto letter = ranges::begin(mark);
  if constexpr (tiny<Mark>) {
    return static_cast<bool>(*place == *letter);
  } else {
    const auto mark_end = ranges::end(mark);
    It it = place;
    while (letter != mark_end && it != last && *it == *letter) {
      ++it;
      ++letter;
    }
    return letter == mark_end;
  }
}
} // namespace detail_lazy_split

/// The parts of a range between the marks in it, as split_view gives them. But
/// a part here finds out only on the way where it ends. So it works for a range
/// that is read once, and has no size.
template <input_range V, forward_range Mark>
  requires view<V> && view<Mark> &&
           indirectly_comparable<iterator_t<V>, iterator_t<Mark>,
                                 ranges::equal_to> &&
           (forward_range<V> || detail_lazy_split::tiny<Mark>)
class lazy_split_view : public view_interface<lazy_split_view<V, Mark>> {
  template <bool Const> class iterator;
  template <bool Const> class part;
  template <bool Const> class part_iterator;
  static constexpr bool simple =
      detail_view::simple<V> && detail_view::simple<Mark>;

  HEADSTART_NO_UNIQUE_ADDRESS V base_ = V();
  HEADSTART_NO_UNIQUE_ADDRESS Mark mark_ = Mark();
  // If the range can be read only once, its iterator is here, and all iterators
  // of the view use this one.
  HEADSTART_NO_UNIQUE_ADDRESS
  conditional_t<forward_range<V>, detail_view::not_cached<0>,
                detail_view::cached<iterator_t<V>>>
      place_{};

public:
  lazy_split_view()
    requires default_initializable<V> && default_initializable<Mark>
  = default;
  constexpr explicit lazy_split_view(V base, Mark mark)
      : base_(static_cast<V &&>(base)), mark_(static_cast<Mark &&>(mark)) {}
  template <input_range R>
    requires constructible_from<V, views::all_t<R>> &&
                 constructible_from<Mark, single_view<range_value_t<R>>>
  constexpr explicit lazy_split_view(R &&range, range_value_t<R> mark)
      : base_(views::all(static_cast<R &&>(range))),
        mark_(views::single(static_cast<range_value_t<R> &&>(mark))) {}

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }

  [[nodiscard]] constexpr auto begin() {
    if constexpr (forward_range<V>) {
      return iterator<simple>(*this, ranges::begin(base_));
    } else {
      place_.make([this] { return ranges::begin(base_); });
      return iterator<false>(*this);
    }
  }
  [[nodiscard]] constexpr auto begin() const
    requires forward_range<V> && forward_range<const V>
  {
    return iterator<true>(*this, ranges::begin(base_));
  }
  [[nodiscard]] constexpr auto end()
    requires forward_range<V> && common_range<V>
  {
    return iterator<simple>(*this, ranges::end(base_));
  }
  [[nodiscard]] constexpr auto end() const {
    if constexpr (forward_range<V> && forward_range<const V> &&
                  common_range<const V>) {
      return iterator<true>(*this, ranges::end(base_));
    } else {
      return default_sentinel;
    }
  }
};
template <class R, class Mark>
lazy_split_view(R &&, Mark &&)
    -> lazy_split_view<views::all_t<R>, views::all_t<Mark>>;
template <input_range R>
lazy_split_view(R &&, range_value_t<R>)
    -> lazy_split_view<views::all_t<R>, single_view<range_value_t<R>>>;

template <input_range V, forward_range Mark>
  requires view<V> && view<Mark> &&
           indirectly_comparable<iterator_t<V>, iterator_t<Mark>,
                                 ranges::equal_to> &&
           (forward_range<V> || detail_lazy_split::tiny<Mark>)
template <bool Const>
class lazy_split_view<V, Mark>::iterator
    : public detail_walk::stepping<
          iterator<Const>, range_difference_t<detail::maybe_const<Const, V>>,
          forward_range<V> ? detail::level::forward : detail::level::input,
          forward_range<V> ? detail::level::input : detail::level::none> {
  using parent = detail::maybe_const<Const, lazy_split_view>;
  using below = detail::maybe_const<Const, V>;

  parent *parent_ = nullptr;
  HEADSTART_NO_UNIQUE_ADDRESS
  conditional_t<forward_range<V>, iterator_t<below>, detail_view::not_cached<0>>
      place_{};
  // Behind a mark at the very end there is one more part, with nothing in it.
  bool one_more_ = false;

  friend class iterator<!Const>;
  friend class part_iterator<Const>;

  [[nodiscard]] constexpr iterator_t<below> &place() noexcept {
    if constexpr (forward_range<V>) {
      return place_;
    } else {
      return *parent_->place_;
    }
  }
  [[nodiscard]] constexpr const iterator_t<below> &place() const noexcept {
    if constexpr (forward_range<V>) {
      return place_;
    } else {
      return *parent_->place_;
    }
  }
  [[nodiscard]] constexpr bool is_at_end() const {
    return place() == ranges::end(parent_->base_);
  }
  /// Goes behind the next mark of one element in a range that is read once.
  constexpr void skip_mark() {
    const auto &mark = *ranges::begin(parent_->mark_);
    while (!is_at_end() && !(*place() == mark)) {
      ++place();
    }
    if (!is_at_end()) {
      ++place();
      one_more_ = is_at_end();
    }
  }

public:
  using value_type = part<Const>;

  iterator() = default;
  constexpr explicit iterator(parent &from)
    requires(!forward_range<V>)
      : parent_(__builtin_addressof(from)) {}
  constexpr iterator(parent &from, iterator_t<below> place)
    requires forward_range<V>
      : parent_(__builtin_addressof(from)),
        place_(static_cast<iterator_t<below> &&>(place)) {}
  constexpr iterator(iterator<!Const> other)
    requires Const && convertible_to<iterator_t<V>, iterator_t<below>>
      : parent_(other.parent_),
        place_(static_cast<iterator_t<V> &&>(other.place_)),
        one_more_(other.one_more_) {}

  [[nodiscard]] constexpr value_type operator*() const {
    return value_type(*this);
  }

  using iterator::stepping::operator++;
  constexpr iterator &operator++() {
    one_more_ = false;
    if (is_at_end()) {
      return *this;
    }
    if constexpr (forward_range<V>) {
      const auto last = ranges::end(parent_->base_);
      const auto mark = detail_split::find_mark(place_, last, parent_->mark_);
      one_more_ = !mark.empty() && mark.end() == last;
      place_ = mark.end();
    } else if constexpr (Mark::size() == 0) {
      ++place();
    } else {
      skip_mark();
    }
    return *this;
  }

  [[nodiscard]] friend constexpr bool operator==(const iterator &a,
                                                 const iterator &b)
    requires forward_range<V>
  {
    return a.place_ == b.place_ && a.one_more_ == b.one_more_;
  }
  [[nodiscard]] friend constexpr bool operator==(const iterator &it,
                                                 default_sentinel_t) {
    return it.is_at_end() && !it.one_more_;
  }
};

/// One part of the range.
template <input_range V, forward_range Mark>
  requires view<V> && view<Mark> &&
           indirectly_comparable<iterator_t<V>, iterator_t<Mark>,
                                 ranges::equal_to> &&
           (forward_range<V> || detail_lazy_split::tiny<Mark>)
template <bool Const>
class lazy_split_view<V, Mark>::part : public view_interface<part<Const>> {
  iterator<Const> first_;

public:
  constexpr explicit part(iterator<Const> first)
      : first_(static_cast<iterator<Const> &&>(first)) {}
  [[nodiscard]] constexpr part_iterator<Const> begin() const {
    return part_iterator<Const>(first_);
  }
  [[nodiscard]] constexpr default_sentinel_t end() const noexcept {
    return default_sentinel;
  }
};

/// Goes through the elements of a part, and looks at each one whether a mark
/// begins there.
template <input_range V, forward_range Mark>
  requires view<V> && view<Mark> &&
           indirectly_comparable<iterator_t<V>, iterator_t<Mark>,
                                 ranges::equal_to> &&
           (forward_range<V> || detail_lazy_split::tiny<Mark>)
template <bool Const>
class lazy_split_view<V, Mark>::part_iterator
    : public detail_walk::stepping<
          part_iterator<Const>,
          range_difference_t<detail::maybe_const<Const, V>>,
          forward_range<V> ? detail::level::forward : detail::level::input,
          detail_walk::weaker(
              detail_walk::old_strength<detail::maybe_const<Const, V>>,
              detail::level::forward)> {
  using below = detail::maybe_const<Const, V>;
  iterator<Const> at_{};
  bool has_moved_ = false;

  [[nodiscard]] constexpr bool is_over() const {
    if (at_.is_at_end()) {
      return true;
    }
    auto &mark = at_.parent_->mark_;
    if (ranges::empty(mark)) {
      return has_moved_;
    }
    return detail_lazy_split::begins_at(at_.place(),
                                        ranges::end(at_.parent_->base_), mark);
  }
  /// Whether ++ also takes a step in the range. Without a mark, each part has
  /// one element, and the outer iterator goes on to the next one.
  static constexpr bool takes_steps() noexcept {
    if constexpr (forward_range<V>) {
      return true;
    } else {
      return Mark::size() != 0;
    }
  }

public:
  using value_type = range_value_t<below>;

  part_iterator() = default;
  constexpr explicit part_iterator(iterator<Const> at)
      : at_(static_cast<iterator<Const> &&>(at)) {}

  [[nodiscard]] constexpr const iterator_t<below> &base() const & noexcept {
    return at_.place();
  }
  [[nodiscard]] constexpr iterator_t<below> base() &&
    requires forward_range<V>
  {
    return static_cast<iterator_t<below> &&>(at_.place());
  }
  [[nodiscard]] constexpr decltype(auto) operator*() const {
    return *at_.place();
  }

  using part_iterator::stepping::operator++;
  constexpr part_iterator &operator++() {
    has_moved_ = true;
    if constexpr (takes_steps()) {
      ++at_.place();
    }
    return *this;
  }

  [[nodiscard]] friend constexpr bool operator==(const part_iterator &a,
                                                 const part_iterator &b)
    requires forward_range<V>
  {
    return a.base() == b.base();
  }
  [[nodiscard]] friend constexpr bool operator==(const part_iterator &it,
                                                 default_sentinel_t) {
    return it.is_over();
  }
  [[nodiscard]] friend constexpr decltype(auto)
  iter_move(const part_iterator &it) noexcept(
      noexcept(ranges::iter_move(it.base()))) {
    return ranges::iter_move(it.base());
  }
  friend constexpr void
  iter_swap(const part_iterator &a, const part_iterator &b) noexcept(
      noexcept(ranges::iter_swap(a.base(), b.base())))
    requires indirectly_swappable<iterator_t<below>>
  {
    ranges::iter_swap(a.base(), b.base());
  }
};

namespace views {
namespace detail_lazy_split {
struct adaptor : detail_pipe::takes_argument<adaptor> {
  using detail_pipe::takes_argument<adaptor>::operator();
  template <viewable_range R, class Mark>
  [[nodiscard]] constexpr auto operator()(R &&range, Mark &&mark) const
      -> decltype(lazy_split_view(static_cast<R &&>(range),
                                  static_cast<Mark &&>(mark))) {
    return lazy_split_view(static_cast<R &&>(range),
                           static_cast<Mark &&>(mark));
  }
};
} // namespace detail_lazy_split
/// What split does, also for a range that can be read only once. A mark of more
/// than one element needs one that can be read again.
inline constexpr detail_lazy_split::adaptor lazy_split{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

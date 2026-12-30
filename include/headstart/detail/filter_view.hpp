#ifndef HEADSTART_DETAIL_FILTER_VIEW_HPP
#define HEADSTART_DETAIL_FILTER_VIEW_HPP

#include "all_view.hpp"
#include "invoke.hpp"
#include "movable_box.hpp"
#include "remembered.hpp"
#include "view_iterator.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The elements for which a function says yes: views::filter.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

/// The elements of a range for which a function gives true. It asks once for
/// each element that somebody goes by, and again on the way back.
template <input_range V, indirect_unary_predicate<iterator_t<V>> Pred>
  requires view<V> && detail::is_object<Pred>
class filter_view : public view_interface<filter_view<V, Pred>> {
  class iterator;
  class sentinel;

  HEADSTART_NO_UNIQUE_ADDRESS V base_ = V();
  HEADSTART_NO_UNIQUE_ADDRESS detail::movable_box<Pred> pred_;
  HEADSTART_NO_UNIQUE_ADDRESS
  conditional_t<forward_range<V>, detail_view::remembered<iterator_t<V>>,
                detail_view::not_remembered>
      first_{};

  constexpr bool wants(const iterator_t<V> &it) const {
    return static_cast<bool>(detail::invoke(*pred_, *it));
  }
  /// The first element from here on for which the function gives true.
  constexpr iterator_t<V> find_from(iterator_t<V> it) {
    const sentinel_t<V> last = ranges::end(base_);
    while (it != last && !wants(it)) {
      ++it;
    }
    return it;
  }
  constexpr iterator_t<V> find_first() {
    return find_from(ranges::begin(base_));
  }

public:
  filter_view()
    requires default_initializable<V> && default_initializable<Pred>
  = default;
  constexpr explicit filter_view(V base, Pred function)
      : base_(static_cast<V &&>(base)),
        pred_(in_place, static_cast<Pred &&>(function)) {}

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }
  [[nodiscard]] constexpr const Pred &pred() const { return *pred_; }

  // They aren't const, because the first element has to be found only once.
  [[nodiscard]] constexpr iterator begin() {
    if constexpr (forward_range<V>) {
      return iterator(*this, first_.get([this] { return find_first(); }));
    } else {
      return iterator(*this, find_first());
    }
  }
  [[nodiscard]] constexpr auto end() {
    if constexpr (common_range<V>) {
      return iterator(*this, ranges::end(base_));
    } else {
      return sentinel(*this);
    }
  }
};
template <class R, class Pred>
filter_view(R &&, Pred) -> filter_view<views::all_t<R>, Pred>;

template <input_range V, indirect_unary_predicate<iterator_t<V>> Pred>
  requires view<V> && detail::is_object<Pred>
class filter_view<V, Pred>::iterator
    : public detail_walk::over<
          iterator, iterator_t<V>,
          detail_walk::weaker(detail_walk::strength<V>,
                              detail::level::bidirectional),
          detail_walk::weaker(detail_walk::old_strength<V>,
                              detail::level::bidirectional)> {
  filter_view *parent_ = nullptr;

public:
  using value_type = range_value_t<V>;

  iterator()
    requires default_initializable<iterator_t<V>>
  = default;
  constexpr iterator(filter_view &parent, iterator_t<V> inner)
      : iterator::over(static_cast<iterator_t<V> &&>(inner)),
        parent_(__builtin_addressof(parent)) {}

  [[nodiscard]] constexpr range_reference_t<V> operator*() const {
    return *this->current;
  }
  [[nodiscard]] constexpr iterator_t<V> operator->() const
    requires detail_walk::has_arrow<iterator_t<V>> && copyable<iterator_t<V>>
  {
    return this->current;
  }

  using iterator::over::operator++;
  using iterator::over::operator--;
  constexpr iterator &operator++() {
    ++this->current;
    this->current =
        parent_->find_from(static_cast<iterator_t<V> &&>(this->current));
    return *this;
  }
  constexpr iterator &operator--()
    requires bidirectional_range<V>
  {
    do {
      --this->current;
    } while (!parent_->wants(this->current));
    return *this;
  }

  [[nodiscard]] friend constexpr range_rvalue_reference_t<V> iter_move(
      const iterator &it) noexcept(noexcept(ranges::iter_move(it.current))) {
    return ranges::iter_move(it.current);
  }
  friend constexpr void
  iter_swap(const iterator &a,
            const iterator &b) noexcept(noexcept(ranges::iter_swap(a.current,
                                                                   b.current)))
    requires indirectly_swappable<iterator_t<V>>
  {
    ranges::iter_swap(a.current, b.current);
  }
};

template <input_range V, indirect_unary_predicate<iterator_t<V>> Pred>
  requires view<V> && detail::is_object<Pred>
class filter_view<V, Pred>::sentinel {
  sentinel_t<V> end_ = sentinel_t<V>();

public:
  sentinel() = default;
  constexpr explicit sentinel(filter_view &parent)
      : end_(ranges::end(parent.base_)) {}

  [[nodiscard]] constexpr sentinel_t<V> base() const { return end_; }
  [[nodiscard]] friend constexpr bool operator==(const iterator &it,
                                                 const sentinel &last) {
    return it.base() == last.end_;
  }
};

namespace views {
namespace detail_filter {
struct adaptor : detail_pipe::takes_argument<adaptor> {
  using detail_pipe::takes_argument<adaptor>::operator();
  template <viewable_range R, class Pred>
    requires constructible_from<decay_t<Pred>, Pred>
  [[nodiscard]] constexpr auto operator()(R &&range, Pred &&pred) const
      -> filter_view<all_t<R>, decay_t<Pred>> {
    return filter_view<all_t<R>, decay_t<Pred>>(
        views::all(static_cast<R &&>(range)), static_cast<Pred &&>(pred));
  }
};
} // namespace detail_filter
/// The elements for which a function gives true:
///
///     for (int even : numbers | hs::views::filter(is_even)) { ... }
inline constexpr detail_filter::adaptor filter{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

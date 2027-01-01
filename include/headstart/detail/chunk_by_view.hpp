#ifndef HEADSTART_DETAIL_CHUNK_BY_VIEW_HPP
#define HEADSTART_DETAIL_CHUNK_BY_VIEW_HPP

#include "all_view.hpp"
#include "invoke.hpp"
#include "movable_box.hpp"
#include "remembered.hpp"
#include "sentinels.hpp"
#include "subrange.hpp"
#include "view_iterator.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Neighbors that belong together: views::chunk_by.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

/// Cuts a range wherever a function says that two neighbors don't belong
/// together. Each part is a subrange.
template <forward_range V,
          indirect_binary_predicate<iterator_t<V>, iterator_t<V>> Pred>
  requires view<V> && detail::is_object<Pred>
class chunk_by_view : public view_interface<chunk_by_view<V, Pred>> {
  class iterator;
  using place = iterator_t<V>;

  HEADSTART_NO_UNIQUE_ADDRESS V base_ = V();
  HEADSTART_NO_UNIQUE_ADDRESS detail::movable_box<Pred> pred_;
  detail_view::remembered<place> first_end_{};

  constexpr bool fit(const place &one, const place &other) {
    return static_cast<bool>(detail::invoke(*pred_, *one, *other));
  }
  /// The end of the part that begins here.
  constexpr place find_end(place at) {
    const auto last = ranges::end(base_);
    if (at == last) {
      return at;
    }
    place before = at;
    ++at;
    while (at != last && fit(before, at)) {
      before = at;
      ++at;
    }
    return at;
  }
  /// The beginning of the part that ends here. There has to be one.
  constexpr place find_begin(place before)
    requires bidirectional_range<V>
  {
    const place first = ranges::begin(base_);
    place at = --before;
    while (at != first && fit(--before, at)) {
      at = before;
    }
    return at;
  }

public:
  chunk_by_view()
    requires default_initializable<V> && default_initializable<Pred>
  = default;
  constexpr explicit chunk_by_view(V base, Pred function)
      : base_(static_cast<V &&>(base)),
        pred_(in_place, static_cast<Pred &&>(function)) {}

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }
  [[nodiscard]] constexpr const Pred &pred() const { return *pred_; }

  // It isn't const, because the end of the first part has to be found once.
  [[nodiscard]] constexpr iterator begin() {
    return iterator(*this, ranges::begin(base_), first_end_.get([this] {
      return find_end(ranges::begin(base_));
    }));
  }
  [[nodiscard]] constexpr auto end() {
    if constexpr (common_range<V>) {
      return iterator(*this, ranges::end(base_), ranges::end(base_));
    } else {
      return default_sentinel;
    }
  }
};
template <class R, class Pred>
chunk_by_view(R &&, Pred) -> chunk_by_view<views::all_t<R>, Pred>;

template <forward_range V,
          indirect_binary_predicate<iterator_t<V>, iterator_t<V>> Pred>
  requires view<V> && detail::is_object<Pred>
class chunk_by_view<V, Pred>::iterator
    : public detail_walk::stepping<iterator, range_difference_t<V>,
                                   detail_walk::weaker(
                                       detail_walk::strength<V>,
                                       detail::level::bidirectional),
                                   detail::level::input> {
  chunk_by_view *parent_ = nullptr;
  place begin_ = place();
  place end_ = place();

  friend chunk_by_view;
  constexpr iterator(chunk_by_view &from, place first, place last)
      : parent_(__builtin_addressof(from)),
        begin_(static_cast<place &&>(first)),
        end_(static_cast<place &&>(last)) {}

public:
  using value_type = subrange<place>;

  iterator() = default;

  [[nodiscard]] constexpr value_type operator*() const {
    return value_type(begin_, end_);
  }

  using iterator::stepping::operator++;
  using iterator::stepping::operator--;
  constexpr iterator &operator++() {
    begin_ = end_;
    end_ = parent_->find_end(begin_);
    return *this;
  }
  constexpr iterator &operator--()
    requires bidirectional_range<V>
  {
    end_ = begin_;
    begin_ = parent_->find_begin(end_);
    return *this;
  }

  [[nodiscard]] friend constexpr bool operator==(const iterator &a,
                                                 const iterator &b) {
    return a.begin_ == b.begin_;
  }
  [[nodiscard]] friend constexpr bool operator==(const iterator &it,
                                                 default_sentinel_t) {
    return it.begin_ == it.end_;
  }
};

namespace views {
namespace detail_chunk_by {
struct adaptor : detail_pipe::takes_argument<adaptor> {
  using detail_pipe::takes_argument<adaptor>::operator();
  template <viewable_range R, class Pred>
    requires constructible_from<decay_t<Pred>, Pred>
  [[nodiscard]] constexpr auto operator()(R &&range, Pred &&pred) const
      -> chunk_by_view<all_t<R>, decay_t<Pred>> {
    return chunk_by_view<all_t<R>, decay_t<Pred>>(
        views::all(static_cast<R &&>(range)), static_cast<Pred &&>(pred));
  }
};
} // namespace detail_chunk_by
/// Parts in which each element fits to the next one:
///
///     numbers | hs::views::chunk_by(hs::less_equal<>()) // runs that go up
inline constexpr detail_chunk_by::adaptor chunk_by{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

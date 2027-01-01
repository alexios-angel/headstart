#ifndef HEADSTART_DETAIL_JOIN_PARTS_HPP
#define HEADSTART_DETAIL_JOIN_PARTS_HPP

#include "all_view.hpp"
#include "array_types.hpp"
#include "movable_box.hpp"
#include "view_cache.hpp"
#include "view_iterator.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What join and join_with share: a range of ranges, and a place in one of the
/// ranges inside of it.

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

/// The range of such a view, and what has to be kept beside it.
template <class V> struct source {
  HEADSTART_NO_UNIQUE_ADDRESS V base = V();
  // If the outer range can be read only once, its iterator is here, and all
  // iterators of the view use this one.
  HEADSTART_NO_UNIQUE_ADDRESS
  conditional_t<forward_range<V>, detail_view::not_cached<0>,
                detail_view::cached<iterator_t<V>>>
      outer{};
  // If the inner ranges don't last, the one that is read now is here.
  HEADSTART_NO_UNIQUE_ADDRESS
  conditional_t<lasts<V>, detail_view::not_cached<1>,
                detail_view::cached<remove_cv_t<range_reference_t<V>>>>
      row{};
};

/// A place in one of the ranges inside of R.
template <class Source, class R> class inside {
  using row_type = range_reference_t<R>;
  using inner_iterator = iterator_t<row_type>;

  HEADSTART_NO_UNIQUE_ADDRESS
  conditional_t<forward_range<R>, iterator_t<R>, detail_view::not_cached<0>>
      outer_{};
  conditional_t<forward_iterator<inner_iterator>, place<inner_iterator>,
                detail::copied_slot<inner_iterator>>
      inner_{};
  Source *source_ = nullptr;

  template <class, class> friend class inside;

public:
  inside() = default;
  /// The first iterator of a range that is read once is in the source already.
  constexpr explicit inside(Source &source)
      : source_(__builtin_addressof(source)) {}
  constexpr inside(Source &source, iterator_t<R> at)
      : outer_(static_cast<iterator_t<R> &&>(at)),
        source_(__builtin_addressof(source)) {}
  template <class OtherSource, class Other>
  constexpr explicit inside(inside<OtherSource, Other> &&other)
      : outer_(static_cast<iterator_t<Other> &&>(other.outer_)),
        source_(other.source_) {
    if (other.inner_.full()) {
      inner_.make(
          static_cast<iterator_t<range_reference_t<Other>> &&>(*other.inner_));
    }
  }

  [[nodiscard]] constexpr iterator_t<R> &outer() noexcept {
    if constexpr (forward_range<R>) {
      return outer_;
    } else {
      return *source_->outer;
    }
  }
  [[nodiscard]] constexpr const iterator_t<R> &outer() const noexcept {
    if constexpr (forward_range<R>) {
      return outer_;
    } else {
      return *source_->outer;
    }
  }
  [[nodiscard]] constexpr inner_iterator &inner() noexcept { return *inner_; }
  [[nodiscard]] constexpr const inner_iterator &inner() const noexcept {
    return *inner_;
  }
  /// The inner range that this is in.
  [[nodiscard]] constexpr auto &row() const {
    if constexpr (lasts<R>) {
      auto &&found = *outer();
      if constexpr (is_bounded_array_v<remove_reference_t<decltype(found)>>) {
        // `found` itself. In a constant, Visual Studio takes that name for the
        // whole table if it is the first row.
        return (&found)[0];
      } else {
        return found;
      }
    } else {
      return *source_->row;
    }
  }

  [[nodiscard]] constexpr Source &source() const noexcept { return *source_; }

  /// There is no inner range here any more.
  [[nodiscard]] constexpr bool is_over() const {
    return outer() == ranges::end(source_->base);
  }
  [[nodiscard]] constexpr bool is_row_over() const {
    return inner() == ranges::end(row());
  }
  /// Goes to the beginning of the inner range.
  constexpr void enter() {
    if constexpr (!lasts<R>) {
      source_->row.make([this]() -> row_type { return *outer(); });
    }
    inner_.make(ranges::begin(row()));
  }
  /// Goes to the end of the inner range before this one.
  constexpr void enter_backwards() {
    --outer_;
    inner_.make(ranges::end(row()));
  }
  /// Forgets the last inner range, so that all ends are equal.
  constexpr void leave() {
    if constexpr (lasts<R>) {
      inner_.reset();
    }
  }

  [[nodiscard]] friend constexpr bool operator==(const inside &a,
                                                 const inside &b)
    requires forward_range<R> && equality_comparable<inner_iterator>
  {
    return a.outer_ == b.outer_ && a.inner_.full() == b.inner_.full() &&
           (!a.inner_.full() || *a.inner_ == *b.inner_);
  }
};

} // namespace detail_join

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

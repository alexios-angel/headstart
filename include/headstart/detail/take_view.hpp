#ifndef HEADSTART_DETAIL_TAKE_VIEW_HPP
#define HEADSTART_DETAIL_TAKE_VIEW_HPP

#include "all_view.hpp"
#include "counted_iterator.hpp"
#include "invoke.hpp"
#include "movable_box.hpp"
#include "sentinels.hpp"
#include "view_part.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The elements at the beginning of a range: views::take and views::take_while.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_take {

/// The end of the first elements, where the end of all isn't known in advance.
template <class S> class end {
  S last_ = S();

  template <class> friend class end;

public:
  end() = default;
  constexpr explicit end(S last) : last_(static_cast<S &&>(last)) {}
  template <class From>
    requires(!same_as<From, S>) && convertible_to<From, S>
  constexpr end(end<From> other) : last_(static_cast<From &&>(other.last_)) {}

  [[nodiscard]] constexpr S base() const { return last_; }
  template <class It>
    requires sentinel_for<S, It>
  [[nodiscard]] friend constexpr bool operator==(const counted_iterator<It> &it,
                                                 const end &last) {
    return it.count() == 0 || it.base() == last.last_;
  }
};

/// The first element for which a function gives false, or the end of all.
template <class S, class Pred> class first_other {
  S last_ = S();
  const Pred *pred_ = nullptr;

  template <class, class> friend class first_other;

public:
  first_other() = default;
  constexpr first_other(S last, const Pred &function)
      : last_(static_cast<S &&>(last)), pred_(__builtin_addressof(function)) {}
  template <class From>
    requires(!same_as<From, S>) && convertible_to<From, S>
  constexpr first_other(first_other<From, Pred> other)
      : last_(static_cast<From &&>(other.last_)), pred_(other.pred_) {}

  [[nodiscard]] constexpr S base() const { return last_; }
  template <class It>
    requires sentinel_for<S, It> && indirect_unary_predicate<const Pred, It>
  [[nodiscard]] friend constexpr bool operator==(const It &it,
                                                 const first_other &last) {
    return it == last.last_ ||
           !static_cast<bool>(detail::invoke(*last.pred_, *it));
  }
};

} // namespace detail_take

/// So many of the first elements of a range, or all if it has fewer.
template <view V> class take_view : public view_interface<take_view<V>> {
  HEADSTART_NO_UNIQUE_ADDRESS V base_ = V();
  range_difference_t<V> count_ = 0;

  template <class R>
  static constexpr bool jumps = random_access_range<R> && sized_range<R>;
  template <class R>
  static constexpr bool counts =
      sized_range<R> || sized_sentinel_for<sentinel_t<R>, iterator_t<R>>;

  // Both work on a constant view and on another one.
  template <class R>
  static constexpr auto first_of(R &base, range_difference_t<R> n) {
    if constexpr (jumps<R>) {
      return ranges::begin(base);
    } else if constexpr (sized_range<R>) {
      // A range that is read once may give away its only iterator here, and
      // then it doesn't know its size any more.
      n = detail_view::at_most(base, n);
      return counted_iterator(ranges::begin(base), n);
    } else {
      auto it = ranges::begin(base);
      if constexpr (counts<R>) {
        const range_difference_t<R> all = ranges::end(base) - it;
        n = all < n ? all : n;
      }
      return counted_iterator(static_cast<iterator_t<R> &&>(it), n);
    }
  }
  template <class R>
  static constexpr auto end_of(R &base, range_difference_t<R> n) {
    if constexpr (jumps<R>) {
      return ranges::begin(base) + detail_view::at_most(base, n);
    } else if constexpr (counts<R>) {
      return default_sentinel;
    } else {
      return detail_take::end<sentinel_t<R>>(ranges::end(base));
    }
  }
  // The limit can have more bits than the size. So both are compared as they
  // are, and the size is as large as what begin() and end() show.
  template <class R>
  static constexpr auto size_of(R &base, range_difference_t<R> n) {
    return static_cast<range_size_t<R>>(detail_view::at_most(base, n));
  }

public:
  take_view()
    requires default_initializable<V>
  = default;
  constexpr explicit take_view(V base, range_difference_t<V> n)
      : base_(static_cast<V &&>(base)), count_(n) {
    HEADSTART_EXPECT(n >= 0, "views::take of less than nothing");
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
    return first_of(base_, count_);
  }
  [[nodiscard]] constexpr auto begin() const
    requires range<const V>
  {
    return first_of(base_, count_);
  }
  [[nodiscard]] constexpr auto end()
    requires(!detail_view::simple<V>)
  {
    return end_of(base_, count_);
  }
  [[nodiscard]] constexpr auto end() const
    requires range<const V>
  {
    return end_of(base_, count_);
  }

  [[nodiscard]] constexpr auto size()
    requires sized_range<V>
  {
    return size_of(base_, count_);
  }
  [[nodiscard]] constexpr auto size() const
    requires sized_range<const V>
  {
    return size_of(base_, count_);
  }
};

template <class R>
take_view(R &&, range_difference_t<R>) -> take_view<views::all_t<R>>;
template <class V>
inline constexpr bool enable_borrowed_range<take_view<V>> =
    enable_borrowed_range<V>;

/// The elements in front of the first one for which a function gives false.
template <view V, class Pred>
  requires input_range<V> && detail::is_object<Pred> &&
           indirect_unary_predicate<const Pred, iterator_t<V>>
class take_while_view : public view_interface<take_while_view<V, Pred>> {
  HEADSTART_NO_UNIQUE_ADDRESS V base_ = V();
  HEADSTART_NO_UNIQUE_ADDRESS detail::movable_box<Pred> pred_;

public:
  take_while_view()
    requires default_initializable<V> && default_initializable<Pred>
  = default;
  constexpr explicit take_while_view(V base, Pred function)
      : base_(static_cast<V &&>(base)),
        pred_(in_place, static_cast<Pred &&>(function)) {}

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }
  [[nodiscard]] constexpr const Pred &pred() const { return *pred_; }

  [[nodiscard]] constexpr auto begin()
    requires(!detail_view::simple<V>)
  {
    return ranges::begin(base_);
  }
  [[nodiscard]] constexpr auto begin() const
    requires range<const V> &&
             indirect_unary_predicate<const Pred, iterator_t<const V>>
  {
    return ranges::begin(base_);
  }
  [[nodiscard]] constexpr auto end()
    requires(!detail_view::simple<V>)
  {
    return detail_take::first_other<sentinel_t<V>, Pred>(ranges::end(base_),
                                                         *pred_);
  }
  [[nodiscard]] constexpr auto end() const
    requires range<const V> &&
             indirect_unary_predicate<const Pred, iterator_t<const V>>
  {
    return detail_take::first_other<sentinel_t<const V>, Pred>(
        ranges::end(base_), *pred_);
  }
};

template <class R, class Pred>
take_while_view(R &&, Pred) -> take_while_view<views::all_t<R>, Pred>;

namespace views {

namespace detail_take {
struct adaptor : detail_pipe::takes_argument<adaptor> {
  using detail_pipe::takes_argument<adaptor>::operator();
  template <viewable_range R, convertible_to<range_difference_t<R>> N>
  [[nodiscard]] constexpr auto operator()(R &&range, N &&n) const {
    using part = detail_view::part_of<remove_cvref_t<R>>;
    const auto many = static_cast<range_difference_t<R>>(static_cast<N &&>(n));
    if constexpr (requires { part::first(range, many); }) {
      return part::first(range, many);
    } else {
      return take_view<all_t<R>>(views::all(static_cast<R &&>(range)), many);
    }
  }
};
struct while_adaptor : detail_pipe::takes_argument<while_adaptor> {
  using detail_pipe::takes_argument<while_adaptor>::operator();
  template <viewable_range R, class Pred>
    requires constructible_from<decay_t<Pred>, Pred>
  [[nodiscard]] constexpr auto operator()(R &&range, Pred &&pred) const
      -> take_while_view<all_t<R>, decay_t<Pred>> {
    return take_while_view<all_t<R>, decay_t<Pred>>(
        views::all(static_cast<R &&>(range)), static_cast<Pred &&>(pred));
  }
};
} // namespace detail_take

/// The first elements, up to a number of them:
///
///     for (int n : numbers | hs::views::take(3)) { ... }
inline constexpr detail_take::adaptor take{};
/// The first elements, as long as a function gives true.
inline constexpr detail_take::while_adaptor take_while{};

} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

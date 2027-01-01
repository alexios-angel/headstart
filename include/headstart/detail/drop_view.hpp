#ifndef HEADSTART_DETAIL_DROP_VIEW_HPP
#define HEADSTART_DETAIL_DROP_VIEW_HPP

#include "all_view.hpp"
#include "invoke.hpp"
#include "movable_box.hpp"
#include "range_steps.hpp"
#include "remembered.hpp"
#include "view_part.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// All but the elements at the beginning of a range: views::drop and
/// views::drop_while.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

/// All elements of a range but so many of the first ones.
template <view V> class drop_view : public view_interface<drop_view<V>> {
  template <class R>
  static constexpr bool jumps = random_access_range<R> && sized_range<R>;

  HEADSTART_NO_UNIQUE_ADDRESS V base_ = V();
  range_difference_t<V> count_ = 0;
  // With a jump it is found at once, and an input range is only walked once.
  HEADSTART_NO_UNIQUE_ADDRESS
  conditional_t<forward_range<V> && !jumps<V>,
                detail_view::remembered<iterator_t<V>>,
                detail_view::not_remembered>
      first_{};

  template <class R>
  static constexpr auto first_of(R &base, range_difference_t<R> n) {
    return ranges::next(ranges::begin(base), n, ranges::end(base));
  }
  // The number can have more bits than the size, so both are compared as they
  // are.
  template <class R>
  static constexpr auto size_of(R &base, range_difference_t<R> n) {
    using size = range_size_t<R>;
    const auto gone = static_cast<size>(detail_view::at_most(base, n));
    return static_cast<size>(ranges::size(base) - gone);
  }

public:
  drop_view()
    requires default_initializable<V>
  = default;
  constexpr explicit drop_view(V base, range_difference_t<V> n)
      : base_(static_cast<V &&>(base)), count_(n) {
    HEADSTART_EXPECT(n >= 0, "views::drop of less than nothing");
  }

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }

  [[nodiscard]] constexpr auto begin()
    requires(!(detail_view::simple<V> && jumps<const V>))
  {
    if constexpr (forward_range<V> && !jumps<V>) {
      return first_.get([this] { return first_of(base_, count_); });
    } else {
      return first_of(base_, count_);
    }
  }
  [[nodiscard]] constexpr auto begin() const
    requires jumps<const V>
  {
    return first_of(base_, count_);
  }
  [[nodiscard]] constexpr auto end()
    requires(!detail_view::simple<V>)
  {
    return ranges::end(base_);
  }
  [[nodiscard]] constexpr auto end() const
    requires range<const V>
  {
    return ranges::end(base_);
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
drop_view(R &&, range_difference_t<R>) -> drop_view<views::all_t<R>>;
template <class V>
inline constexpr bool enable_borrowed_range<drop_view<V>> =
    enable_borrowed_range<V>;

/// The elements from the first one on for which a function gives false.
template <view V, class Pred>
  requires input_range<V> && detail::is_object<Pred> &&
           indirect_unary_predicate<const Pred, iterator_t<V>>
class drop_while_view : public view_interface<drop_while_view<V, Pred>> {
  HEADSTART_NO_UNIQUE_ADDRESS V base_ = V();
  HEADSTART_NO_UNIQUE_ADDRESS detail::movable_box<Pred> pred_;
  HEADSTART_NO_UNIQUE_ADDRESS
  conditional_t<forward_range<V>, detail_view::remembered<iterator_t<V>>,
                detail_view::not_remembered>
      first_{};

  constexpr iterator_t<V> find_first() {
    iterator_t<V> it = ranges::begin(base_);
    const sentinel_t<V> last = ranges::end(base_);
    const Pred &goes = *pred_;
    while (it != last && static_cast<bool>(detail::invoke(goes, *it))) {
      ++it;
    }
    return it;
  }

public:
  drop_while_view()
    requires default_initializable<V> && default_initializable<Pred>
  = default;
  constexpr explicit drop_while_view(V base, Pred function)
      : base_(static_cast<V &&>(base)),
        pred_(in_place, static_cast<Pred &&>(function)) {}

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }
  [[nodiscard]] constexpr const Pred &pred() const { return *pred_; }

  // It isn't const, because the first element has to be found only once.
  [[nodiscard]] constexpr iterator_t<V> begin() {
    if constexpr (forward_range<V>) {
      return first_.get([this] { return find_first(); });
    } else {
      return find_first();
    }
  }
  [[nodiscard]] constexpr auto end() { return ranges::end(base_); }
};

template <class R, class Pred>
drop_while_view(R &&, Pred) -> drop_while_view<views::all_t<R>, Pred>;
template <class V, class Pred>
inline constexpr bool enable_borrowed_range<drop_while_view<V, Pred>> =
    enable_borrowed_range<V>;

namespace views {

namespace detail_drop {
struct adaptor : detail_pipe::takes_argument<adaptor> {
  using detail_pipe::takes_argument<adaptor>::operator();
  template <viewable_range R, convertible_to<range_difference_t<R>> N>
  [[nodiscard]] constexpr auto operator()(R &&range, N &&n) const {
    using part = detail_view::part_of<remove_cvref_t<R>>;
    const auto many = static_cast<range_difference_t<R>>(static_cast<N &&>(n));
    if constexpr (requires { part::rest(range, many); }) {
      return part::rest(range, many);
    } else {
      return drop_view<all_t<R>>(views::all(static_cast<R &&>(range)), many);
    }
  }
};
struct while_adaptor : detail_pipe::takes_argument<while_adaptor> {
  using detail_pipe::takes_argument<while_adaptor>::operator();
  template <viewable_range R, class Pred>
    requires constructible_from<decay_t<Pred>, Pred>
  [[nodiscard]] constexpr auto operator()(R &&range, Pred &&pred) const
      -> drop_while_view<all_t<R>, decay_t<Pred>> {
    return drop_while_view<all_t<R>, decay_t<Pred>>(
        views::all(static_cast<R &&>(range)), static_cast<Pred &&>(pred));
  }
};
} // namespace detail_drop

/// All but so many of the first elements.
inline constexpr detail_drop::adaptor drop{};
/// All but the first elements for which a function gives true.
inline constexpr detail_drop::while_adaptor drop_while{};

} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

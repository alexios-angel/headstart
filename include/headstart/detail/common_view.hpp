#ifndef HEADSTART_DETAIL_COMMON_VIEW_HPP
#define HEADSTART_DETAIL_COMMON_VIEW_HPP

#include "all_view.hpp"
#include "common_iterator.hpp"
#include "range_steps.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Ranges for functions that want two iterators of one type: views::common.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

/// A range whose end is no iterator, with one type for both.
template <view V>
  requires(!common_range<V>) && copyable<iterator_t<V>>
class common_view : public view_interface<common_view<V>> {
  HEADSTART_NO_UNIQUE_ADDRESS V base_ = V();

  // Both work on a constant view and on another one.
  template <class R>
  static constexpr bool jumps = random_access_range<R> && sized_range<R>;
  template <class R>
  using either = common_iterator<iterator_t<R>, sentinel_t<R>>;
  template <class R> static constexpr auto first_of(R &base) {
    if constexpr (jumps<R>) {
      return ranges::begin(base);
    } else {
      return either<R>(ranges::begin(base));
    }
  }
  template <class R> static constexpr auto end_of(R &base) {
    if constexpr (jumps<R>) {
      return ranges::begin(base) + ranges::distance(base);
    } else {
      return either<R>(ranges::end(base));
    }
  }

public:
  common_view()
    requires default_initializable<V>
  = default;
  constexpr explicit common_view(V base) : base_(static_cast<V &&>(base)) {}

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }

  [[nodiscard]] constexpr auto begin()
    requires(!detail_view::simple<V>)
  {
    return first_of(base_);
  }
  [[nodiscard]] constexpr auto begin() const
    requires range<const V>
  {
    return first_of(base_);
  }
  [[nodiscard]] constexpr auto end()
    requires(!detail_view::simple<V>)
  {
    return end_of(base_);
  }
  [[nodiscard]] constexpr auto end() const
    requires range<const V>
  {
    return end_of(base_);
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
template <class R> common_view(R &&) -> common_view<views::all_t<R>>;
template <class V>
inline constexpr bool enable_borrowed_range<common_view<V>> =
    enable_borrowed_range<V>;

namespace views {
namespace detail_common {
struct adaptor : range_adaptor_closure<adaptor> {
  template <viewable_range R>
    requires common_range<R> || copyable<iterator_t<R>>
  [[nodiscard]] constexpr auto operator()(R &&range) const {
    if constexpr (common_range<R>) {
      return views::all(static_cast<R &&>(range));
    } else {
      return common_view<all_t<R>>(views::all(static_cast<R &&>(range)));
    }
  }
};
} // namespace detail_common
/// The same elements, with an end of the same type as the beginning. Functions
/// that are older than C++20 want it so.
inline constexpr detail_common::adaptor common{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

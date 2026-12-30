#ifndef HEADSTART_DETAIL_AS_RVALUE_VIEW_HPP
#define HEADSTART_DETAIL_AS_RVALUE_VIEW_HPP

#include "all_view.hpp"
#include "move_iterator.hpp"
#include "move_sentinel.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The same elements, so that whoever reads them takes them away:
/// views::as_rvalue.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

/// Gives each element of another view as a temporary, so that a copy of it is
/// a move.
template <view V>
  requires input_range<V>
class as_rvalue_view : public view_interface<as_rvalue_view<V>> {
  HEADSTART_NO_UNIQUE_ADDRESS V base_ = V();

  template <class R> static constexpr auto end_of(R &base) {
    if constexpr (common_range<R>) {
      return move_iterator<iterator_t<R>>(ranges::end(base));
    } else {
      return move_sentinel<sentinel_t<R>>(ranges::end(base));
    }
  }

public:
  as_rvalue_view()
    requires default_initializable<V>
  = default;
  constexpr explicit as_rvalue_view(V base) : base_(static_cast<V &&>(base)) {}

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }

  [[nodiscard]] constexpr auto begin()
    requires(!detail_view::simple<V>)
  {
    return move_iterator<iterator_t<V>>(ranges::begin(base_));
  }
  [[nodiscard]] constexpr auto begin() const
    requires range<const V>
  {
    return move_iterator<iterator_t<const V>>(ranges::begin(base_));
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
template <class R> as_rvalue_view(R &&) -> as_rvalue_view<views::all_t<R>>;
template <class V>
inline constexpr bool enable_borrowed_range<as_rvalue_view<V>> =
    enable_borrowed_range<V>;

namespace views {
namespace detail_as_rvalue {
struct adaptor : range_adaptor_closure<adaptor> {
  template <viewable_range R>
    requires input_range<R>
  [[nodiscard]] constexpr auto operator()(R &&range) const {
    if constexpr (same_as<range_rvalue_reference_t<R>, range_reference_t<R>>) {
      return views::all(static_cast<R &&>(range));
    } else {
      return as_rvalue_view<all_t<R>>(views::all(static_cast<R &&>(range)));
    }
  }
};
} // namespace detail_as_rvalue
/// The same elements as temporaries. A container that is made of them takes
/// their values away instead of making copies:
///
///     auto words = old | hs::views::as_rvalue | hs::ranges::to<hs::vector>();
inline constexpr detail_as_rvalue::adaptor as_rvalue{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

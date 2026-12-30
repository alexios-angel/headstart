#ifndef HEADSTART_DETAIL_REVERSE_VIEW_HPP
#define HEADSTART_DETAIL_REVERSE_VIEW_HPP

#include "all_view.hpp"
#include "range_steps.hpp"
#include "remembered.hpp"
#include "reverse_iterator.hpp"
#include "subrange.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The elements of a range from the last to the first: views::reverse.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

/// The elements of a range from the last to the first.
template <view V>
  requires bidirectional_range<V>
class reverse_view : public view_interface<reverse_view<V>> {
  // An end of another type says only where to stop, so somebody has to walk
  // there, unless a jump leads to it.
  static constexpr bool walks =
      !common_range<V> && !(random_access_range<V> &&
                            sized_sentinel_for<sentinel_t<V>, iterator_t<V>>);

  HEADSTART_NO_UNIQUE_ADDRESS V base_ = V();
  HEADSTART_NO_UNIQUE_ADDRESS
  conditional_t<walks, detail_view::remembered<iterator_t<V>>,
                detail_view::not_remembered>
      last_{};

public:
  reverse_view()
    requires default_initializable<V>
  = default;
  constexpr explicit reverse_view(V base) : base_(static_cast<V &&>(base)) {}

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }

  [[nodiscard]] constexpr reverse_iterator<iterator_t<V>> begin() {
    using it = reverse_iterator<iterator_t<V>>;
    if constexpr (common_range<V>) {
      return it(ranges::end(base_));
    } else if constexpr (walks) {
      return it(last_.get([this] {
        return ranges::next(ranges::begin(base_), ranges::end(base_));
      }));
    } else {
      return it(ranges::next(ranges::begin(base_), ranges::end(base_)));
    }
  }
  [[nodiscard]] constexpr auto begin() const
    requires common_range<const V>
  {
    return reverse_iterator<iterator_t<const V>>(ranges::end(base_));
  }
  [[nodiscard]] constexpr reverse_iterator<iterator_t<V>> end() {
    return reverse_iterator<iterator_t<V>>(ranges::begin(base_));
  }
  [[nodiscard]] constexpr auto end() const
    requires common_range<const V>
  {
    return reverse_iterator<iterator_t<const V>>(ranges::begin(base_));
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
template <class R> reverse_view(R &&) -> reverse_view<views::all_t<R>>;
template <class V>
inline constexpr bool enable_borrowed_range<reverse_view<V>> =
    enable_borrowed_range<V>;

namespace views {
namespace detail_reverse {
/// What is turned around already is only turned back.
template <class R> struct turned_back {};
template <class V> struct turned_back<reverse_view<V>> {
  template <class R> [[nodiscard]] static constexpr V of(R &&range) {
    return static_cast<R &&>(range).base();
  }
};
template <class It, subrange_kind Kind>
struct turned_back<subrange<reverse_iterator<It>, reverse_iterator<It>, Kind>> {
  using part = subrange<reverse_iterator<It>, reverse_iterator<It>, Kind>;
  [[nodiscard]] static constexpr subrange<It, It, Kind> of(part range) {
    using result = subrange<It, It, Kind>;
    if constexpr (Kind == subrange_kind::sized) {
      return result(range.end().base(), range.begin().base(), range.size());
    } else {
      return result(range.end().base(), range.begin().base());
    }
  }
};

struct adaptor : range_adaptor_closure<adaptor> {
  template <viewable_range R>
    requires bidirectional_range<R>
  [[nodiscard]] constexpr auto operator()(R &&range) const {
    using back = turned_back<remove_cvref_t<R>>;
    if constexpr (requires { back::of(static_cast<R &&>(range)); }) {
      return back::of(static_cast<R &&>(range));
    } else {
      return reverse_view<all_t<R>>(views::all(static_cast<R &&>(range)));
    }
  }
};
} // namespace detail_reverse
/// The elements from the last to the first:
///
///     for (int n : numbers | hs::views::reverse) { ... }
inline constexpr detail_reverse::adaptor reverse{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

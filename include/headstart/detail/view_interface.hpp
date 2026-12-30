#ifndef HEADSTART_DETAIL_VIEW_INTERFACE_HPP
#define HEADSTART_DETAIL_VIEW_INTERFACE_HPP

#include "const_ends.hpp"
#include "raise.hpp"
#include "range_concepts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What every view can do, made from its begin() and end().

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {
/// What isn't the class itself, so that a constructor for everything else
/// doesn't stand in the way of a copy.
template <class T, class Self>
concept different_from = !same_as<remove_cvref_t<T>, remove_cvref_t<Self>>;
} // namespace detail

namespace ranges {
// They aren't members, because a user's class would inherit their names.
namespace detail_view {
template <class V> constexpr bool has_nothing(V &view) {
  if constexpr (sized_range<V>) {
    return ranges::size(view) == 0;
  } else {
    return ranges::begin(view) == ranges::end(view);
  }
}
template <class V> constexpr auto length(V &view) {
  return static_cast<detail::unsigned_of<range_difference_t<V>>>(
      ranges::end(view) - ranges::begin(view));
}
template <class V> constexpr decltype(auto) first(V &view) {
  HEADSTART_EXPECT(!ranges::empty(view), "an empty view has no first element");
  return *ranges::begin(view);
}
template <class V> constexpr decltype(auto) last(V &view) {
  HEADSTART_EXPECT(!ranges::empty(view), "an empty view has no last element");
  auto it = ranges::end(view);
  return *--it;
}
} // namespace detail_view

/// The base class of a view, which has only begin() and end() itself:
///
///     struct digits : hs::ranges::view_interface<digits> {
///       const char *begin() const;
///       const char *end() const;
///     };
///     digits().front(); // and back(), [2], size(), empty(), data(), if (view)
///
/// Each of them is there when the iterators can do what it takes.
template <class Derived>
  requires(__is_class(Derived)) && same_as<Derived, remove_cv_t<Derived>>
class view_interface {
public:
  // Each asks for a D, not for Derived, because clang up to 15 would look at
  // the conditions before the class is complete.
  template <class D = Derived>
    requires sized_range<D> || forward_range<D>
  [[nodiscard]] constexpr bool empty() {
    return detail_view::has_nothing(static_cast<D &>(*this));
  }
  template <class D = Derived>
    requires sized_range<const D> || forward_range<const D>
  [[nodiscard]] constexpr bool empty() const {
    return detail_view::has_nothing(static_cast<const D &>(*this));
  }

  template <class D = Derived>
    requires requires(D &view) { ranges::empty(view); }
  constexpr explicit operator bool() {
    return !ranges::empty(static_cast<D &>(*this));
  }
  template <class D = Derived>
    requires requires(const D &view) { ranges::empty(view); }
  constexpr explicit operator bool() const {
    return !ranges::empty(static_cast<const D &>(*this));
  }

  template <class D = Derived>
    requires range<D> && contiguous_iterator<iterator_t<D>>
  [[nodiscard]] constexpr auto data() {
    return headstart::to_address(ranges::begin(static_cast<D &>(*this)));
  }
  template <class D = Derived>
    requires range<const D> && contiguous_iterator<iterator_t<const D>>
  [[nodiscard]] constexpr auto data() const {
    return headstart::to_address(ranges::begin(static_cast<const D &>(*this)));
  }

  template <class D = Derived>
    requires forward_range<D> &&
             sized_sentinel_for<sentinel_t<D>, iterator_t<D>>
  [[nodiscard]] constexpr auto size() {
    return detail_view::length(static_cast<D &>(*this));
  }
  template <class D = Derived>
    requires forward_range<const D> &&
             sized_sentinel_for<sentinel_t<const D>, iterator_t<const D>>
  [[nodiscard]] constexpr auto size() const {
    return detail_view::length(static_cast<const D &>(*this));
  }

  template <class D = Derived>
    requires forward_range<D>
  [[nodiscard]] constexpr decltype(auto) front() {
    return detail_view::first(static_cast<D &>(*this));
  }
  template <class D = Derived>
    requires forward_range<const D>
  [[nodiscard]] constexpr decltype(auto) front() const {
    return detail_view::first(static_cast<const D &>(*this));
  }

  template <class D = Derived>
    requires bidirectional_range<D> && common_range<D>
  [[nodiscard]] constexpr decltype(auto) back() {
    return detail_view::last(static_cast<D &>(*this));
  }
  template <class D = Derived>
    requires bidirectional_range<const D> && common_range<const D>
  [[nodiscard]] constexpr decltype(auto) back() const {
    return detail_view::last(static_cast<const D &>(*this));
  }

  template <random_access_range R = Derived>
  [[nodiscard]] constexpr decltype(auto)
  operator[](range_difference_t<R> index) {
    return ranges::begin(static_cast<Derived &>(*this))[index];
  }
  template <random_access_range R = const Derived>
  [[nodiscard]] constexpr decltype(auto)
  operator[](range_difference_t<R> index) const {
    return ranges::begin(static_cast<const Derived &>(*this))[index];
  }

  template <input_range R = Derived> [[nodiscard]] constexpr auto cbegin() {
    return ranges::cbegin(static_cast<Derived &>(*this));
  }
  template <input_range R = const Derived>
  [[nodiscard]] constexpr auto cbegin() const {
    return ranges::cbegin(static_cast<const Derived &>(*this));
  }
  template <input_range R = Derived> [[nodiscard]] constexpr auto cend() {
    return ranges::cend(static_cast<Derived &>(*this));
  }
  template <input_range R = const Derived>
  [[nodiscard]] constexpr auto cend() const {
    return ranges::cend(static_cast<const Derived &>(*this));
  }
};

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

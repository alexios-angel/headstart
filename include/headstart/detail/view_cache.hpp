#ifndef HEADSTART_DETAIL_VIEW_CACHE_HPP
#define HEADSTART_DETAIL_VIEW_CACHE_HPP

#include "movable_box.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What a view keeps for its iterators, because their range can be read only
/// once.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_view {
/// An object that a view makes when an iterator needs it. A copy of the view
/// begins without one.
template <class T> class cached {
  /// What the function gives becomes the object itself, without a move.
  struct made {
    T value;
    template <class F>
    constexpr explicit made(F &function) : value(function()) {}
  };
  detail::slot<made> slot_;

public:
  cached() = default;
  constexpr cached(const cached & /*other*/) noexcept : cached() {}
  constexpr cached(cached &&other) noexcept : cached() { other.slot_.reset(); }
  constexpr cached &operator=(const cached &other) noexcept {
    if (this != &other) {
      slot_.reset();
    }
    return *this;
  }
  constexpr cached &operator=(cached &&other) noexcept {
    slot_.reset();
    other.slot_.reset();
    return *this;
  }
  ~cached() = default;

  [[nodiscard]] constexpr T &operator*() noexcept { return (*slot_).value; }
  template <class F> constexpr void make(F function) { slot_.make(function); }
};
/// Takes its place in a view that doesn't need one. Two of them can only share
/// their room if they are of different types.
template <int Which> struct not_cached {};
} // namespace detail_view

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

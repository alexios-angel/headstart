#ifndef HEADSTART_DETAIL_REMEMBERED_HPP
#define HEADSTART_DETAIL_REMEMBERED_HPP

#include "../config.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The first element of a view, when it takes long to find.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {
namespace detail_view {
/// A place in a range that takes long to find, so that a view finds it only
/// once. A copy of the view has to find it again, among its own elements.
template <class It> class remembered {
  It place_ = It();
  bool known_ = false;

public:
  remembered() = default;
  constexpr remembered(const remembered &) noexcept : remembered() {}
  constexpr remembered(remembered &&other) noexcept : remembered() {
    other.known_ = false;
  }
  constexpr remembered &operator=(const remembered &other) noexcept {
    known_ = known_ && this == &other;
    return *this;
  }
  constexpr remembered &operator=(remembered &&other) noexcept {
    known_ = false;
    other.known_ = false;
    return *this;
  }
  ~remembered() = default;

  template <class Find> constexpr const It &get(Find find) {
    if (!known_) {
      place_ = find();
      known_ = true;
    }
    return place_;
  }
};
struct not_remembered {};
} // namespace detail_view
} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

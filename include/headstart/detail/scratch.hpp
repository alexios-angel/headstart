#ifndef HEADSTART_DETAIL_SCRATCH_HPP
#define HEADSTART_DETAIL_SCRATCH_HPP

#include "allocator.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Memory in which an algorithm puts elements aside. It is quicker with it, but
/// works without, so nothing is thrown when the system has none left.

// <new> has these, but takes long to read. For Microsoft's compiler it has been
// read in construct.hpp.
#if !HEADSTART_MSVC
namespace std {
struct nothrow_t;
} // namespace std
// NOLINTBEGIN(readability-redundant-declaration)
[[nodiscard]] void *operator new(decltype(sizeof(0)),
                                 const std::nothrow_t &) noexcept;
[[nodiscard]] void *operator new(decltype(sizeof(0)), std::align_val_t,
                                 const std::nothrow_t &) noexcept;
// NOLINTEND(readability-redundant-declaration)
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Whether this runs in a constant that can't get memory for a T.
template <class T> constexpr bool lacks_memory() noexcept {
#if HEADSTART_CONSTANT_MEMORY
  return !begins_in_constants<T> && __builtin_is_constant_evaluated();
#else
  return __builtin_is_constant_evaluated();
#endif
}

/// In place of std::nothrow, which is a part of the C++ library, so a program
/// without one doesn't link with it. Nobody reads it.
inline const std::nothrow_t &no_exception() noexcept {
  static constexpr char anything = 0;
  return reinterpret_cast<const std::nothrow_t &>(anything);
}

/// Memory for elements, or none. No objects are in it.
template <class T> struct room_for {
  T *first;
  size_t count;

  /// Whether it is enough for so many. A size_t may be too short for their
  /// number, so that it got less memory than they need.
  template <class Count>
  [[nodiscard]] constexpr bool is_enough_for(Count many) const noexcept {
    return static_cast<decltype(many + count)>(many) <= count;
  }
};

/// Gets the memory, and gives it back in the end.
template <class T> class scratch {
public:
  HEADSTART_CONSTEXPR20 explicit scratch(size_t count) : count_(count) {
    if (count > static_cast<size_t>(-1) / sizeof(T)) {
      return; // A number can't say how many bytes that would be.
    }
#if HEADSTART_CONSTANT_MEMORY
    if (__builtin_is_constant_evaluated()) {
      first_ = detail::allocate<T>(count);
      return;
    }
#endif
    void *place = nullptr;
    if constexpr (needs_alignment<T>) {
      place = ::operator new(count * sizeof(T),
                             static_cast<std::align_val_t>(alignof(T)),
                             detail::no_exception());
    } else {
      place = ::operator new(count * sizeof(T), detail::no_exception());
    }
    first_ = static_cast<T *>(place);
  }
  scratch(const scratch &) = delete;
  scratch &operator=(const scratch &) = delete;
  HEADSTART_CONSTEXPR20 ~scratch() {
    if (first_ != nullptr) {
      detail::free(first_, count_);
    }
  }

  [[nodiscard]] HEADSTART_CONSTEXPR20 room_for<T> room() const noexcept {
    return {first_, first_ != nullptr ? count_ : 0};
  }

private:
  T *first_ = nullptr;
  size_t count_;
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

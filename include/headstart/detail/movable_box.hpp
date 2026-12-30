#ifndef HEADSTART_DETAIL_MOVABLE_BOX_HPP
#define HEADSTART_DETAIL_MOVABLE_BOX_HPP

#include "../concepts.hpp"
#include "construct.hpp"
#include "iterator_traits.hpp"
#include "sequence.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What a view keeps beside its range: a function, or a value.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// An object that may be missing. optional can do more, but it takes a compiler
/// much longer to read.
template <class T> class slot {
  union {
    char nothing = 0;
    T value;
  };
  bool full_ = false;

public:
  constexpr slot() noexcept {}
  slot(const slot &) = delete;
  slot &operator=(const slot &) = delete;
  constexpr ~slot() { reset(); }

  [[nodiscard]] constexpr bool full() const noexcept { return full_; }
  [[nodiscard]] constexpr T &operator*() noexcept { return value; }
  [[nodiscard]] constexpr const T &operator*() const noexcept { return value; }
  constexpr void reset() noexcept {
    if (full_) {
      detail::unmake(value);
      full_ = false;
    }
  }
  template <class... Args> constexpr T &make(Args &&...args) {
    reset();
    detail::make(__builtin_addressof(value), static_cast<Args &&>(args)...);
    full_ = true;
    return value;
  }
};

/// An object of which a copy can be assigned, or that can only be moved, and
/// that by an assignment, too.
template <class T>
concept assigns_itself = copyable<T> || (movable<T> && !copy_constructible<T>);

/// An object that may be missing and that can be copied and moved. For an
/// assignment, T needs none of its own: the old object is ended and a new one
/// made in its place.
template <class T> class copied_slot : public slot<T> {
  template <class From> constexpr void take(From &&other) {
    this->reset();
    if (other.full()) {
      this->make(static_cast<From &&>(other).give());
    }
  }
  constexpr T &&give() && { return static_cast<T &&>(**this); }
  constexpr const T &give() const & { return **this; }

public:
  copied_slot() = default;
  constexpr copied_slot(const copied_slot &other)
    requires copy_constructible<T>
      : copied_slot() {
    take(other);
  }
  constexpr copied_slot(copied_slot &&other) noexcept(
      is_nothrow_constructible_v<T, T>)
      : copied_slot() {
    take(static_cast<copied_slot &&>(other));
  }
  constexpr copied_slot &operator=(const copied_slot &other)
    requires copy_constructible<T>
  {
    if (this != &other) {
      take(other);
    }
    return *this;
  }
  constexpr copied_slot &
  operator=(copied_slot &&other) noexcept(is_nothrow_constructible_v<T, T>) {
    if (this != &other) {
      take(static_cast<copied_slot &&>(other));
    }
    return *this;
  }
  ~copied_slot() = default;
};

/// Makes a type assignable. Views have to be, but a lambda that keeps
/// something isn't. This is for a T whose move may fail, after which there is
/// none.
template <move_constructible T>
  requires is_object<T>
class movable_box {
  copied_slot<T> kept_;

public:
  constexpr movable_box()
    requires default_initializable<T>
  {
    kept_.make();
  }
  template <class... Args>
  constexpr explicit movable_box(in_place_t /*tag*/, Args &&...args) {
    kept_.make(static_cast<Args &&>(args)...);
  }

  [[nodiscard]] constexpr T &operator*() noexcept { return *kept_; }
  [[nodiscard]] constexpr const T &operator*() const noexcept { return *kept_; }
};

/// The same for a T whose move never fails, so that there always is one.
template <move_constructible T>
  requires is_object<T> && (!assigns_itself<T>) &&
           is_nothrow_constructible_v<T, T>
class movable_box<T> {
  // It isn't marked as one that may share its room, because then no other
  // object could take its place.
  T value_ = T();

  constexpr void replace(T &&by) noexcept {
    detail::unmake(value_);
    detail::make(__builtin_addressof(value_), static_cast<T &&>(by));
  }

public:
  movable_box()
    requires default_initializable<T>
  = default;
  template <class... Args>
  constexpr explicit movable_box(in_place_t /*tag*/, Args &&...args) noexcept(
      is_nothrow_constructible_v<T, Args...>)
      : value_(static_cast<Args &&>(args)...) {}
  movable_box(const movable_box &) = default;
  movable_box(movable_box &&) = default;
  constexpr movable_box &operator=(const movable_box &other)
    requires copy_constructible<T>
  {
    if (this != &other) {
      replace(T(other.value_));
    }
    return *this;
  }
  constexpr movable_box &operator=(movable_box &&other) noexcept {
    if (this != &other) {
      replace(static_cast<T &&>(other.value_));
    }
    return *this;
  }
  ~movable_box() = default;

  [[nodiscard]] constexpr T &operator*() noexcept { return value_; }
  [[nodiscard]] constexpr const T &operator*() const noexcept { return value_; }
};

/// The same for a T that needs no help.
template <move_constructible T>
  requires is_object<T> && assigns_itself<T>
class movable_box<T> {
  HEADSTART_NO_UNIQUE_ADDRESS T value_ = T();

public:
  movable_box()
    requires default_initializable<T>
  = default;
  template <class... Args>
  constexpr explicit movable_box(in_place_t /*tag*/, Args &&...args) noexcept(
      is_nothrow_constructible_v<T, Args...>)
      : value_(static_cast<Args &&>(args)...) {}

  [[nodiscard]] constexpr T &operator*() noexcept { return value_; }
  [[nodiscard]] constexpr const T &operator*() const noexcept { return value_; }
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

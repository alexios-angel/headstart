#ifndef HEADSTART_DETAIL_CONSTRUCT_HPP
#define HEADSTART_DETAIL_CONSTRUCT_HPP

#include "destructible.hpp"
#include <initializer_list>

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

#if HEADSTART_MSVC
extern "C" {
long _InterlockedIncrement(long volatile *);
long _InterlockedDecrement(long volatile *);
}
#endif

/// \file
/// Making and ending objects at a given place, also in a constant.

// In a constant GCC and clang make an object at a given place only in a
// function that is called std::construct_at, and only with the placement new of
// std. <new> has it, but takes long to read, and with libstdc++ the declaration
// is enough. It is constexpr there since C++26.
#if defined(__GLIBCXX__) && HEADSTART_STANDARD <= 202302L
// NOLINTNEXTLINE(readability-redundant-declaration)
[[nodiscard]] void *operator new(decltype(sizeof(0)), void *) noexcept;
#elif __has_include(<new>)
#include <new>
#else
[[nodiscard]] constexpr void *operator new(decltype(sizeof(0)),
                                           void *place) noexcept {
  return place;
}
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {
/// Where an object is made. It leads std::construct_at to the function below.
template <class T> struct here {
  T *place;
};
struct placement {};
} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

// The one that is used at run time.
[[nodiscard]] inline void *operator new(decltype(sizeof(0)),
                                        headstart::detail::placement,
                                        void *place) noexcept {
  return place;
}
inline void operator delete(void *, headstart::detail::placement,
                            void *) noexcept {}

#if HEADSTART_CONSTANT_MEMORY
namespace std {
template <class T, class... Args>
constexpr T *construct_at(headstart::detail::here<T> to, Args &&...args) {
  HEADSTART_MSVC_CONSTEXPR return ::new (
      const_cast<void *>(static_cast<const volatile void *>(to.place)))
      T(static_cast<Args &&>(args)...);
}
} // namespace std
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Makes an object at a place that has none.
template <class T, class... Args>
constexpr T *
make(T *place,
     Args &&...args) noexcept(is_nothrow_constructible_v<T, Args...>) {
#if HEADSTART_CONSTANT_MEMORY
  if (__builtin_is_constant_evaluated()) {
    return std::construct_at(here<T>{place}, static_cast<Args &&>(args)...);
  }
#endif
  return ::new (placement{},
                const_cast<void *>(static_cast<const volatile void *>(place)))
      T(static_cast<Args &&>(args)...);
}

/// Ends an object, or each one of an array.
template <class T> constexpr void unmake([[maybe_unused]] T &object) noexcept {
  if constexpr (!ends_as_bytes<T>) {
    object.~T();
  }
}
template <class T, size_t N>
constexpr void unmake([[maybe_unused]] T (&objects)[N]) noexcept {
  if constexpr (!ends_as_bytes<T>) {
    for (T &object : objects) {
      detail::unmake(object);
    }
  }
}

/// Counts for several threads at once.
constexpr void count_up(int &users) noexcept {
  if (__builtin_is_constant_evaluated()) {
    ++users;
    return;
  }
#if HEADSTART_MSVC
  _InterlockedIncrement(reinterpret_cast<volatile long *>(&users));
#else
  __atomic_fetch_add(&users, 1, __ATOMIC_RELAXED);
#endif
}
/// Gives the number that is left.
constexpr int count_down(int &users) noexcept {
  if (__builtin_is_constant_evaluated()) {
    return --users;
  }
#if HEADSTART_MSVC
  return _InterlockedDecrement(reinterpret_cast<volatile long *>(&users));
#else
  return __atomic_sub_fetch(&users, 1, __ATOMIC_ACQ_REL);
#endif
}

} // namespace detail

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

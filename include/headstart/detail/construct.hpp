#ifndef HEADSTART_DETAIL_CONSTRUCT_HPP
#define HEADSTART_DETAIL_CONSTRUCT_HPP

#include "destructible.hpp"
#include "initializer_list.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Making and ending objects at a given place, also in a constant.

// In a constant GCC and clang make an object at a given place only in a
// function that is called std::construct_at, and only with the placement new of
// std. <new> has it, but takes long to read. With libstdc++ the declaration is
// enough. It is constexpr there since C++26. libc++ has a small part of <new>.
#if defined(__GLIBCXX__) && HEADSTART_STANDARD <= 202302L
// NOLINTNEXTLINE(readability-redundant-declaration)
[[nodiscard]] void *operator new(decltype(sizeof(0)), void *) noexcept;
#elif __has_include(<__new/placement_new_delete.h>)
#include <__new/placement_new_delete.h>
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
struct placement {};
} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

// The one that is used at run time. It doesn't say noexcept, because compilers
// would then ask for each object whether there is a place for it.
[[nodiscard]] inline void *
operator new(decltype(sizeof(0)), headstart::detail::placement, void *place) {
  return place;
}
inline void operator delete(void *, headstart::detail::placement,
                            void *) noexcept {}

#if HEADSTART_CONSTANT_MEMORY
namespace std {
// Only construct_at<0>(place) comes here. The one of std wants a type there,
// and nobody else says a number. Visual Studio 2019 doesn't read the body: for
// any function of this name it makes an object at the first argument.
template <int, class T, class... Args>
constexpr T *construct_at(T *place, Args &&...args) {
  HEADSTART_MSVC_CONSTEXPR return ::new (
      const_cast<void *>(static_cast<const volatile void *>(place)))
      T(static_cast<Args &&>(args)...);
}
} // namespace std
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

#if !HEADSTART_CONSTANT_MEMORY
/// Whether a constant of C++17 can make a T. There is no place without an
/// object in it, so a new one is written over the old one.
template <class T>
inline constexpr bool is_written_over =
    ends_as_bytes<T> && __is_assignable(T &, T);
#endif

/// Makes an object at a place that has none.
template <class T, class... Args>
constexpr T *
make(T *place,
     Args &&...args) noexcept(is_nothrow_constructible_v<T, Args...>) {
#if HEADSTART_CONSTANT_MEMORY
  if (__builtin_is_constant_evaluated()) {
    return std::construct_at<0>(place, static_cast<Args &&>(args)...);
  }
#else
  if constexpr (is_written_over<T>) {
    if (__builtin_is_constant_evaluated()) {
      *place = T(static_cast<Args &&>(args)...);
      return place;
    }
  }
#endif
  // NOLINTNEXTLINE(bugprone-unhandled-exception-at-new): it asks for no memory.
  return ::new (placement{},
                const_cast<void *>(static_cast<const volatile void *>(place)))
      T(static_cast<Args &&>(args)...);
}

/// Makes an object of nothing. A number may then be anything, but 0 in a
/// constant.
template <class T> constexpr void make_empty(T *place) {
#if HEADSTART_CONSTANT_MEMORY
  if (__builtin_is_constant_evaluated()) {
    std::construct_at<0>(place);
    return;
  }
#else
  if constexpr (is_written_over<T>) {
    if (__builtin_is_constant_evaluated()) {
      *place = T();
      return;
    }
  }
#endif
  ::new (placement{},
         const_cast<void *>(static_cast<const volatile void *>(place))) T;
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

} // namespace detail

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

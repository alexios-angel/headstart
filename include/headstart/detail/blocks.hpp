#ifndef HEADSTART_DETAIL_BLOCKS_HPP
#define HEADSTART_DETAIL_BLOCKS_HPP

#include "core.hpp"

#if HEADSTART_MSVC
// It belongs to the compiler, not to its standard library, and declares the
// functions below, which GCC and clang know by themselves.
#include <vcruntime_string.h>
#endif

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Whole blocks of bytes, for run time only. The compiler turns a small block
/// into a few instructions, and a large one into a call.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

#if HEADSTART_MSVC
#define HEADSTART_BLOCK_FUNCTION(name) ::name
#else
#define HEADSTART_BLOCK_FUNCTION(name) __builtin_##name
#endif

HEADSTART_TRUSTED_WRITES_BEGIN
/// Copies bytes to a place that doesn't overlap.
inline void copy_bytes(void *to, const void *from, size_t count) noexcept {
  HEADSTART_BLOCK_FUNCTION(memcpy)(to, from, count);
}
/// Copies bytes to a place that may overlap.
inline void move_bytes(void *to, const void *from, size_t count) noexcept {
  HEADSTART_BLOCK_FUNCTION(memmove)(to, from, count);
}
/// Gives each byte the same value.
inline void fill_bytes(void *to, unsigned char value, size_t count) noexcept {
  HEADSTART_BLOCK_FUNCTION(memset)(to, value, count);
}
/// Negative, 0 or positive, as the first bytes that differ are ordered.
[[nodiscard]] inline int compare_bytes(const void *a, const void *b,
                                       size_t count) noexcept {
  return HEADSTART_BLOCK_FUNCTION(memcmp)(a, b, count);
}
/// Where a byte is, or nullptr. It has to stay a function that isn't constexpr:
/// GCC 10, 11, and 14 to 16 in C++26 work out __builtin_memchr(text + 3, ...)
/// in a constexpr function while they compile, and add the 3 twice.
[[nodiscard]] inline const void *
find_byte(const void *from, unsigned char value, size_t count) noexcept {
  return HEADSTART_BLOCK_FUNCTION(memchr)(from, value, count);
}
HEADSTART_TRUSTED_WRITES_END
#undef HEADSTART_BLOCK_FUNCTION

/// Whether move_elements() works at this moment. In a constant only clang can
/// do it, where it takes one step for all elements.
constexpr bool can_move_elements() noexcept {
#ifdef __clang__
  return true;
#else
  return !__builtin_is_constant_evaluated();
#endif
}
/// Copies elements to a place that may overlap. Their type has to be trivially
/// copyable, and there has to be one at least.
template <class T>
constexpr void move_elements(T *to, const T *from, size_t count) noexcept {
#ifdef __clang__
  __builtin_memmove(static_cast<void *>(to), from, count * sizeof(T));
#else
  detail::move_bytes(to, from, count * sizeof(T));
#endif
}

/// Whether two places are one. In a constant, GCC before 12 can't compare
/// places of different objects, and then they aren't.
template <class T>
constexpr bool is_same_place(const T *a, const T *b) noexcept {
#if HEADSTART_GCC && HEADSTART_GCC < 12
  return __builtin_constant_p(a == b) && a == b;
#else
  return a == b;
#endif
}
/// Moves elements to a place that may overlap, also in a constant.
template <class T>
constexpr void shift_elements(T *to, const T *from, size_t count) noexcept {
  if (detail::can_move_elements()) {
    detail::move_elements(to, from, count);
    return;
  }
  // In a constant < can't compare places of two rows, but == can.
  size_t before = 0;
  while (before != count && !detail::is_same_place<T>(from + before, to)) {
    ++before;
  }
  for (size_t i = 0; i < count; ++i) {
    const size_t at = before == count ? i : count - 1 - i;
    to[at] = from[at];
  }
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

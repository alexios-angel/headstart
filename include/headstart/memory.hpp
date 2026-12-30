#ifndef HEADSTART_MEMORY_HPP
#define HEADSTART_MEMORY_HPP

#include "detail/allocator_traits.hpp"
#include "detail/hash.hpp"
#include "detail/share.hpp"
#include "detail/uninitialized.hpp"
#include "detail/unique_ptr.hpp"
#include "detail/uses_allocator.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Memory and who owns it, as in <memory>.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Says to the compiler that a pointer is a multiple of N. Nobody checks it.
template <size_t N, class T>
[[nodiscard]] constexpr T *assume_aligned(T *pointer) {
  static_assert(N != 0 && (N & (N - 1)) == 0, "N has to be a power of two");
  if (__builtin_is_constant_evaluated()) {
    return pointer;
  }
#if HEADSTART_MSVC
  __assume(reinterpret_cast<size_t>(pointer) % N == 0);
  return pointer;
#else
  return static_cast<T *>(__builtin_assume_aligned(pointer, N));
#endif
}
/// Whether the address is a multiple of N.
template <size_t N, class T>
[[nodiscard]] bool is_sufficiently_aligned(T *pointer) noexcept {
  return reinterpret_cast<size_t>(pointer) % N == 0;
}
/// Moves a pointer to the next multiple of `alignment`, if this many bytes fit
/// in there, and takes the bytes in between off the room.
inline void *align(size_t alignment, size_t bytes, void *&pointer,
                   size_t &room) noexcept {
  const size_t skipped = -reinterpret_cast<size_t>(pointer) & (alignment - 1);
  if (room < skipped || room - skipped < bytes) {
    return nullptr;
  }
  room -= skipped;
  pointer = static_cast<unsigned char *>(pointer) + skipped;
  return pointer;
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

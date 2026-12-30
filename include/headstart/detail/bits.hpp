#ifndef HEADSTART_DETAIL_BITS_HPP
#define HEADSTART_DETAIL_BITS_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

#if HEADSTART_MSVC
extern "C" {
unsigned char _BitScanForward64(unsigned long *, unsigned long long);
unsigned char _BitScanReverse64(unsigned long *, unsigned long long);
unsigned char _BitScanForward(unsigned long *, unsigned long);
unsigned char _BitScanReverse(unsigned long *, unsigned long);
unsigned long long __cdecl _byteswap_uint64(unsigned long long);
}
#endif

/// \file
/// Counting bits in numbers of 64 bits, the way the processor does it.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

using uint64 = unsigned long long;

#if HEADSTART_MSVC
/// leading_zeros() for constants, where the processor can't be asked.
constexpr int find_leading_zeros(uint64 value) noexcept {
  int zeros = 0;
  for (int half = 32; half != 0; half /= 2) {
    if ((value >> (64 - half)) == 0) {
      zeros += half;
      value <<= half;
    }
  }
  return zeros;
}
#endif

/// The zeros in front of the highest one. The number must not be 0.
constexpr int leading_zeros(uint64 value) noexcept {
#if HEADSTART_MSVC
  if (__builtin_is_constant_evaluated()) {
    return detail::find_leading_zeros(value);
  } else {
    unsigned long index = 0;
#if defined(_M_X64) || defined(_M_ARM64)
    _BitScanReverse64(&index, value);
#else
    if (_BitScanReverse(&index, static_cast<unsigned long>(value >> 32))) {
      index += 32;
    } else {
      _BitScanReverse(&index, static_cast<unsigned long>(value));
    }
#endif
    return 63 - static_cast<int>(index);
  }
#else
  return __builtin_clzll(value);
#endif
}

/// The zeros behind the lowest one. The number must not be 0.
constexpr int trailing_zeros(uint64 value) noexcept {
#if HEADSTART_MSVC
  if (__builtin_is_constant_evaluated()) {
    return 63 - detail::leading_zeros(value & (0 - value));
  } else {
    unsigned long index = 0;
#if defined(_M_X64) || defined(_M_ARM64)
    _BitScanForward64(&index, value);
#else
    if (!_BitScanForward(&index, static_cast<unsigned long>(value))) {
      _BitScanForward(&index, static_cast<unsigned long>(value >> 32));
      index += 32;
    }
#endif
    return static_cast<int>(index);
  }
#else
  return __builtin_ctzll(value);
#endif
}

constexpr int count_ones(uint64 value) noexcept {
#if HEADSTART_MSVC
  value -= (value >> 1) & 0x5555555555555555;
  value = (value & 0x3333333333333333) + ((value >> 2) & 0x3333333333333333);
  value = (value + (value >> 4)) & 0x0f0f0f0f0f0f0f0f;
  return static_cast<int>((value * 0x0101010101010101) >> 56);
#else
  return __builtin_popcountll(value);
#endif
}

/// The eight bytes in the opposite order.
constexpr uint64 swap_bytes(uint64 value) noexcept {
#if HEADSTART_MSVC
  if (!__builtin_is_constant_evaluated()) {
    return _byteswap_uint64(value);
  }
  value = (value & 0x00000000ffffffff) << 32 | value >> 32;
  value =
      (value & 0x0000ffff0000ffff) << 16 | (value >> 16 & 0x0000ffff0000ffff);
  return (value & 0x00ff00ff00ff00ff) << 8 | (value >> 8 & 0x00ff00ff00ff00ff);
#else
  return __builtin_bswap64(value);
#endif
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

#ifndef HEADSTART_DETAIL_WIDE_MULTIPLY_HPP
#define HEADSTART_DETAIL_WIDE_MULTIPLY_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

#if defined(_M_X64) && HEADSTART_MSVC
extern "C" unsigned long long _umul128(unsigned long long, unsigned long long,
                                       unsigned long long *);
#pragma intrinsic(_umul128)
#elif defined(_M_ARM64) && HEADSTART_MSVC
extern "C" unsigned long long __umulh(unsigned long long, unsigned long long);
#pragma intrinsic(__umulh)
#endif

/// \file
/// The product of two numbers of 64 bits, with all of its 128 bits.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// A number of 128 bits in two halves, for compilers that have no such type.
struct wide_number {
  unsigned long long high;
  unsigned long long low;
};

/// multiply_wide() by hand, from four products of 32 bits.
constexpr wide_number multiply_halves(unsigned long long a,
                                      unsigned long long b) noexcept {
  constexpr unsigned long long half = 0xffffffff;
  const unsigned long long low = (a & half) * (b & half);
  const unsigned long long left = ((a >> 32U) * (b & half)) + (low >> 32U);
  const unsigned long long right = ((a & half) * (b >> 32U)) + (left & half);
  const unsigned long long high = (a >> 32U) * (b >> 32U);
  return {high + (left >> 32U) + (right >> 32U), (right << 32U) | (low & half)};
}

constexpr wide_number multiply_wide(unsigned long long a,
                                    unsigned long long b) noexcept {
#ifdef __SIZEOF_INT128__
  const uint128 product = static_cast<uint128>(a) * b;
  const auto low = static_cast<unsigned long long>(product);
  return {static_cast<unsigned long long>(product >> 64U), low};
#else
#if defined(_M_X64) && HEADSTART_MSVC
  if (!__builtin_is_constant_evaluated()) {
    unsigned long long high = 0;
    const unsigned long long low = _umul128(a, b, &high);
    return {high, low};
  }
#elif defined(_M_ARM64) && HEADSTART_MSVC
  if (!__builtin_is_constant_evaluated()) {
    return {__umulh(a, b), a * b};
  }
#endif
  return detail::multiply_halves(a, b);
#endif
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

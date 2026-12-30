#ifndef HEADSTART_ARCH_ARM64_MATH_HPP
#define HEADSTART_ARCH_ARM64_MATH_HPP

#include "../detail/core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Functions of <cmath> that are an instruction here. The builtin of a compiler
/// would call the C library for numbers below 0.

#ifdef __aarch64__
#define HEADSTART_ARCH_MATH 1
namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::arch {

inline double square_root(double x) noexcept {
  __asm__("fsqrt %d0, %d0" : "+w"(x));
  return x;
}
inline float square_root(float x) noexcept {
  __asm__("fsqrt %s0, %s0" : "+w"(x));
  return x;
}

} // namespace detail::arch
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

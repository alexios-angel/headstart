#ifndef HEADSTART_DETAIL_NUMBER_KINDS_HPP
#define HEADSTART_DETAIL_NUMBER_KINDS_HPP

#include "../config.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What fpclassify and ilogb of <cmath> return. Every C library has its own
/// numbers for that, as the macros FP_NAN and others of <math.h>.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

struct number_kinds {
  int nan;
  int infinite;
  int zero;
  int subnormal;
  int normal;
};
// Their <math.h> isn't read for that, because it is as large as this library.
#ifdef FP_NAN
inline constexpr number_kinds kinds = {FP_NAN, FP_INFINITE, FP_ZERO,
                                       FP_SUBNORMAL, FP_NORMAL};
#elif defined(__APPLE__)
inline constexpr number_kinds kinds = {1, 2, 3, 5, 4};
#elif defined(__MINGW32__)
inline constexpr number_kinds kinds = {0x100, 0x500, 0x4000, 0x4400, 0x400};
#elif defined(_WIN32)
inline constexpr number_kinds kinds = {2, 1, 0, -2, -1};
#elif defined(__FreeBSD__) || defined(__ANDROID__)
inline constexpr number_kinds kinds = {2, 1, 16, 8, 4};
#else // glibc and musl
inline constexpr number_kinds kinds = {0, 1, 2, 3, 4};
#endif

/// The exponents of numbers that have none.
struct missing_exponents {
  int zero;
  int nan;
};
inline constexpr int most_int = static_cast<int>(~0U >> 1U);
#ifdef FP_ILOGB0
inline constexpr missing_exponents no_exponent = {FP_ILOGB0, FP_ILOGBNAN};
#elif defined(_WIN32)
inline constexpr missing_exponents no_exponent = {-most_int - 1, most_int};
#elif defined(__FreeBSD__) || defined(__ANDROID__) ||                          \
    (defined(__gnu_linux__) && !defined(__x86_64__) && !defined(__i386__))
inline constexpr missing_exponents no_exponent = {-most_int, most_int};
#else // glibc for x86, musl and macOS
inline constexpr missing_exponents no_exponent = {-most_int - 1, -most_int - 1};
#endif

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

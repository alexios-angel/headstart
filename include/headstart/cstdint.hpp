#ifndef HEADSTART_CSTDINT_HPP
#define HEADSTART_CSTDINT_HPP

#include "detail/core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Whole numbers with a known number of bits, as in <cstdint>.

namespace headstart {
inline namespace HEADSTART_ABI {

#if HEADSTART_MSVC
using int8_t = signed char;
using int16_t = short;
using int32_t = int;
using int64_t = long long;
using uint8_t = unsigned char;
using uint16_t = unsigned short;
using uint32_t = unsigned;
using uint64_t = unsigned long long;
using int_fast8_t = signed char;
using int_fast16_t = int;
using int_fast32_t = int;
using int_fast64_t = long long;
using uint_fast8_t = unsigned char;
using uint_fast16_t = unsigned;
using uint_fast32_t = unsigned;
using uint_fast64_t = unsigned long long;
using int_least8_t = int8_t;
using int_least16_t = int16_t;
using int_least32_t = int32_t;
using int_least64_t = int64_t;
using uint_least8_t = uint8_t;
using uint_least16_t = uint16_t;
using uint_least32_t = uint32_t;
using uint_least64_t = uint64_t;
using intmax_t = long long;
using uintmax_t = unsigned long long;
#else
using int8_t = __INT8_TYPE__;
using int16_t = __INT16_TYPE__;
using int32_t = __INT32_TYPE__;
using int64_t = __INT64_TYPE__;
using uint8_t = __UINT8_TYPE__;
using uint16_t = __UINT16_TYPE__;
using uint32_t = __UINT32_TYPE__;
using uint64_t = __UINT64_TYPE__;
using int_fast8_t = __INT_FAST8_TYPE__;
#if defined(__clang__) && defined(__linux__)
// Here clang has other types than GCC and the libc, and files of both have to
// fit together.
using int_fast16_t = ptrdiff_t;
using int_fast32_t = ptrdiff_t;
using uint_fast16_t = size_t;
using uint_fast32_t = size_t;
#else
using int_fast16_t = __INT_FAST16_TYPE__;
using int_fast32_t = __INT_FAST32_TYPE__;
using uint_fast16_t = __UINT_FAST16_TYPE__;
using uint_fast32_t = __UINT_FAST32_TYPE__;
#endif
using int_fast64_t = __INT_FAST64_TYPE__;
using uint_fast8_t = __UINT_FAST8_TYPE__;
using uint_fast64_t = __UINT_FAST64_TYPE__;
using int_least8_t = __INT_LEAST8_TYPE__;
using int_least16_t = __INT_LEAST16_TYPE__;
using int_least32_t = __INT_LEAST32_TYPE__;
using int_least64_t = __INT_LEAST64_TYPE__;
using uint_least8_t = __UINT_LEAST8_TYPE__;
using uint_least16_t = __UINT_LEAST16_TYPE__;
using uint_least32_t = __UINT_LEAST32_TYPE__;
using uint_least64_t = __UINT_LEAST64_TYPE__;
using intmax_t = __INTMAX_TYPE__;
using uintmax_t = __UINTMAX_TYPE__;
#endif
// Not __INTPTR_TYPE__: Linux's headers for ARM give that macro another meaning.
using intptr_t = ptrdiff_t;
using uintptr_t = size_t;

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

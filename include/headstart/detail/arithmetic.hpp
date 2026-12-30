#ifndef HEADSTART_DETAIL_ARITHMETIC_HPP
#define HEADSTART_DETAIL_ARITHMETIC_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Which types are numbers, and which one is the counterpart of another with or
/// without a sign.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

template <class T> inline constexpr bool is_integer = false;
template <class T> inline constexpr bool is_float = false;
#define HEADSTART_INTEGER(...)                                                 \
  template <> inline constexpr bool is_integer<__VA_ARGS__> = true
HEADSTART_INTEGER(bool);
HEADSTART_INTEGER(char);
HEADSTART_INTEGER(signed char);
HEADSTART_INTEGER(unsigned char);
HEADSTART_INTEGER(wchar_t);
#ifdef __cpp_char8_t
HEADSTART_INTEGER(char8_t);
#endif
HEADSTART_INTEGER(char16_t);
HEADSTART_INTEGER(char32_t);
HEADSTART_INTEGER(short);
HEADSTART_INTEGER(unsigned short);
HEADSTART_INTEGER(int);
HEADSTART_INTEGER(unsigned);
HEADSTART_INTEGER(long);
HEADSTART_INTEGER(unsigned long);
HEADSTART_INTEGER(long long);
HEADSTART_INTEGER(unsigned long long);
#ifdef __SIZEOF_INT128__
HEADSTART_INTEGER(int128);
HEADSTART_INTEGER(uint128);
#endif
#undef HEADSTART_INTEGER
template <> inline constexpr bool is_float<float> = true;
template <> inline constexpr bool is_float<double> = true;
template <> inline constexpr bool is_float<long double> = true;
#ifdef __STDCPP_FLOAT16_T__
template <> inline constexpr bool is_float<_Float16> = true;
#endif
#if defined(__STDCPP_FLOAT32_T__) && HEADSTART_GCC
template <> inline constexpr bool is_float<_Float32> = true;
#endif
#if defined(__STDCPP_FLOAT64_T__) && HEADSTART_GCC
template <> inline constexpr bool is_float<_Float64> = true;
#endif
#if defined(__STDCPP_FLOAT128_T__) && HEADSTART_GCC
template <> inline constexpr bool is_float<_Float128> = true;
#endif
#if defined(__STDCPP_BFLOAT16_T__) && HEADSTART_GCC
template <> inline constexpr bool is_float<decltype(0.0bf16)> = true;
#endif

/// The whole numbers of each size, the most common type first.
template <size_t> struct sized_integer {};
#define HEADSTART_SIZED(size, ...)                                             \
  template <> struct sized_integer<size> {                                     \
    using with_sign = signed __VA_ARGS__;                                      \
    using without_sign = unsigned __VA_ARGS__;                                 \
  }
HEADSTART_SIZED(1, char);
HEADSTART_SIZED(2, short);
HEADSTART_SIZED(4, int);
HEADSTART_SIZED(8, long long);
#ifdef __SIZEOF_INT128__
template <> struct sized_integer<16> {
  using with_sign = int128;
  using without_sign = uint128;
};
#endif
#undef HEADSTART_SIZED
/// A type with a sign and its counterpart without one. All others take the
/// smallest one of their size.
template <class T> struct sign_pair {
  using with_sign =
      conditional_t<sizeof(T) == sizeof(long) && sizeof(long) != sizeof(int),
                    long, typename sized_integer<sizeof(T)>::with_sign>;
  using without_sign =
      conditional_t<sizeof(T) == sizeof(long) && sizeof(long) != sizeof(int),
                    unsigned long,
                    typename sized_integer<sizeof(T)>::without_sign>;
};
#define HEADSTART_PAIR(...)                                                    \
  template <> struct sign_pair<signed __VA_ARGS__> {                           \
    using with_sign = signed __VA_ARGS__;                                      \
    using without_sign = unsigned __VA_ARGS__;                                 \
  };                                                                           \
  template <>                                                                  \
  struct sign_pair<unsigned __VA_ARGS__> : sign_pair<signed __VA_ARGS__> {}
HEADSTART_PAIR(int);
HEADSTART_PAIR(long);
HEADSTART_PAIR(long long);
#undef HEADSTART_PAIR
template <class T>
using unsigned_of = typename sign_pair<remove_cv_t<T>>::without_sign;

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

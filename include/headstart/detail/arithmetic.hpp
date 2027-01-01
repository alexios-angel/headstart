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

/// The type T, but a compiler doesn't know it before the template is used. So
/// it doesn't make the functions for it either.
template <int Never, class T> using when_used = enable_if_t<Never == 0, T>;

/// Whether T is one of the other types.
#if HEADSTART_MSVC
template <class T, class... Types>
inline constexpr bool is_one_of = (is_same_v<T, Types> || ...);
#else
template <class T, class... Types>
inline constexpr bool is_one_of = (__is_same(T, Types) || ...);
#endif

template <class T>
inline constexpr bool is_integer =
    is_one_of<T, bool, char, signed char, unsigned char, wchar_t,
#ifdef __cpp_char8_t
              char8_t,
#endif
#ifdef __SIZEOF_INT128__
              int128, uint128,
#endif
              char16_t, char32_t, short, unsigned short, int, unsigned, long,
              unsigned long, long long, unsigned long long>;
template <class T>
inline constexpr bool is_float = is_one_of<T, float,
#ifdef __STDCPP_FLOAT16_T__
                                           _Float16,
#endif
#if HEADSTART_GCC && defined(__STDCPP_FLOAT32_T__)
                                           _Float32,
#endif
#if HEADSTART_GCC && defined(__STDCPP_FLOAT64_T__)
                                           _Float64,
#endif
#if HEADSTART_GCC && defined(__STDCPP_FLOAT128_T__)
                                           _Float128,
#endif
#if HEADSTART_GCC && defined(__STDCPP_BFLOAT16_T__)
                                           decltype(0.0bf16),
#endif
                                           double, long double>;

/// Whether a type of numbers has negative ones.
template <class T>
inline constexpr bool has_sign = static_cast<T>(-1) < static_cast<T>(0);

template <class T> constexpr bool is_nan(T value) noexcept {
  return value != value; // NOLINT(misc-redundant-expression)
}

/// Two types of whole numbers have the same size: long and long long, or int
/// and long. This is the second one.
inline constexpr bool has_large_long = sizeof(long) == sizeof(long long);
using twin = conditional_t<has_large_long, long long, long>;
using unsigned_twin =
    conditional_t<has_large_long, unsigned long long, unsigned long>;

/// The whole numbers of each size.
template <size_t, bool IsTwin = false> struct sized_integer {};
template <> struct sized_integer<1> {
  using with_sign = signed char;
  using without_sign = unsigned char;
};
template <> struct sized_integer<2> {
  using with_sign = short;
  using without_sign = unsigned short;
};
template <> struct sized_integer<4> {
  using with_sign = int;
  using without_sign = unsigned;
};
template <> struct sized_integer<8> {
  using with_sign = conditional_t<has_large_long, long, long long>;
  using without_sign =
      conditional_t<has_large_long, unsigned long, unsigned long long>;
};
#ifdef __SIZEOF_INT128__
template <> struct sized_integer<16> {
  using with_sign = int128;
  using without_sign = uint128;
};
#endif
template <> struct sized_integer<sizeof(twin), true> {
  using with_sign = twin;
  using without_sign = unsigned_twin;
};
/// A type with a sign and its counterpart without one.
template <class T>
using sign_pair =
    sized_integer<sizeof(T), is_same_v<T, twin> || is_same_v<T, unsigned_twin>>;
template <class T>
using unsigned_of = typename sign_pair<remove_cv_t<T>>::without_sign;
/// A distance as a length. A row of numbers can be longer than the largest
/// distance. Then the distance is below 0, and only this is right. A class that
/// stands for a distance has room for all of them.
template <class T> constexpr auto as_length(const T &distance) noexcept {
  if constexpr (is_integer<T>) {
    return static_cast<unsigned_of<T>>(distance);
  } else {
    return distance;
  }
}
/// The number with the other sign. The smallest one has none, and stays as it
/// is.
template <class T> constexpr T opposite(T number) noexcept {
  return static_cast<T>(unsigned_of<T>{0} -
                        static_cast<unsigned_of<T>>(number));
}

/// The bytes of a value as another type of the same size. GCC 10 can't do it in
/// a constant.
template <class To, class From>
constexpr To raw_bits(const From &value) noexcept {
  static_assert(sizeof(To) == sizeof(From));
#if HEADSTART_HAS_BUILTIN(__builtin_bit_cast) || HEADSTART_MSVC ||             \
    HEADSTART_GCC >= 11
  return __builtin_bit_cast(To, value);
#else
  To bits{};
  __builtin_memcpy(&bits, &value, sizeof(To));
  return bits;
#endif
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

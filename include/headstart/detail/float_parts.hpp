#ifndef HEADSTART_DETAIL_FLOAT_PARTS_HPP
#define HEADSTART_DETAIL_FLOAT_PARTS_HPP

#include "arithmetic.hpp"
#include "bits.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Floating-point numbers as whole numbers: each one is mantissa * 2^exponent.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// How many bits a mantissa has, with the first one, which isn't stored.
template <class T>
inline constexpr int mantissa_bits = sizeof(T) == 4 ? 24 : 53;
#if !HEADSTART_MSVC
template <> inline constexpr int mantissa_bits<long double> = __LDBL_MANT_DIG__;
#endif
#ifdef __STDCPP_FLOAT16_T__
template <> inline constexpr int mantissa_bits<_Float16> = 11;
#endif
#if HEADSTART_GCC && defined(__STDCPP_BFLOAT16_T__)
template <> inline constexpr int mantissa_bits<decltype(0.0bf16)> = 8;
#endif
#if HEADSTART_GCC && defined(__STDCPP_FLOAT128_T__)
template <> inline constexpr int mantissa_bits<_Float128> = 113;
#endif
/// The type that a processor's instructions take for a T of 24 or 53 bits. A
/// long double has 53 where it is the same as a double, on macOS with arm64 for
/// one.
template <class T>
using processor_float = conditional_t<mantissa_bits<T> == 24, float, double>;
/// Whether a number is the sum of two doubles, as a long double of PowerPC. The
/// compiler gives it 106 bits.
template <class T> inline constexpr bool is_pair = mantissa_bits<T> == 106;
/// How many bits are for the exponent. The long double of x86 has 64 bits, and
/// unused ones.
template <class T>
inline constexpr int exponent_bits =
    is_pair<T>               ? 11
    : mantissa_bits<T> == 64 ? 15
                             : (8 * int{sizeof(T)}) - mantissa_bits<T>;
/// How many exponents there are, with the one of 0 and that of infinity.
template <class T>
inline constexpr int exponent_count =
    static_cast<int>(1U << unsigned{exponent_bits<T>});
/// The exponent of the smallest numbers.
template <class T>
inline constexpr int lowest_exponent =
    3 - (exponent_count<T> / 2) - (is_pair<T> ? 53 : mantissa_bits<T>);
/// The exponent of infinity and NaN. That of the largest numbers is one less.
template <class T>
inline constexpr int infinite_exponent =
    1 + (exponent_count<T> / 2) - mantissa_bits<T>;

/// The mantissa has its first bit unless the exponent is the lowest one. That
/// of infinity is 0, and that of NaN isn't.
template <class T> struct float_parts {
  uint64 mantissa;
  int exponent;
};

/// Whether a number has a minus, which 0 and NaN can have, too.
template <class T> constexpr bool is_negative(T value) noexcept {
#if HEADSTART_GCC == 10
  return __builtin_signbit(value) != 0;
#else
  if constexpr (mantissa_bits<T> == 64 || is_pair<T>) {
    return __builtin_copysignl(1, value) < 0;
  } else {
    using bits = typename sized_integer<sizeof(T)>::without_sign;
    return detail::raw_bits<bits>(value) >> ((8 * sizeof(T)) - 1) != 0;
  }
#endif
}
template <class T> constexpr T absolute(T value) noexcept {
#if !HEADSTART_MSVC
  if constexpr (is_same_v<T, double>) {
    return __builtin_fabs(value);
  } else if constexpr (is_same_v<T, float>) {
    return __builtin_fabsf(value);
  } else if constexpr (is_same_v<T, long double>) {
    return __builtin_fabsl(value);
  } else
#endif
  {
    return detail::is_negative(value) ? -value : value;
  }
}

#if HEADSTART_GCC == 10
/// take_apart() for a constant without __builtin_bit_cast.
template <class T>
constexpr float_parts<T> take_apart_slowly(T value) noexcept {
  const T size = detail::is_negative(value) ? -value : value;
  if (size != size || size == static_cast<T>(__builtin_huge_val())) {
    const uint64 quiet = uint64{1} << unsigned{mantissa_bits<T> - 2};
    return {size != size ? quiet : 0, infinite_exponent<T>};
  }
  const int exponent =
      size == 0 ? 0 : __builtin_ilogb(size) - mantissa_bits<T> + 1;
  const int real_exponent = size == 0 || exponent < lowest_exponent<T>
                                ? lowest_exponent<T>
                                : exponent;
  return {static_cast<uint64>(__builtin_scalbn(size, -real_exponent)),
          real_exponent};
}
#endif

template <class T> constexpr float_parts<T> take_apart(T value) noexcept {
#if HEADSTART_GCC == 10
  if (__builtin_is_constant_evaluated()) {
    return detail::take_apart_slowly(value);
  }
#endif
  constexpr unsigned stored = mantissa_bits<T> - 1;
  constexpr uint64 hidden = uint64{1} << stored;
  const uint64 bits =
      detail::raw_bits<typename sized_integer<sizeof(T)>::without_sign>(value);
  const auto biased = static_cast<int>(
      (bits >> stored) & static_cast<unsigned>(exponent_count<T> - 1));
  const uint64 fraction = bits & (hidden - 1);
  if (biased == 0) {
    return {fraction, lowest_exponent<T>};
  }
  if (biased == exponent_count<T> - 1) {
    return {fraction, infinite_exponent<T>};
  }
  return {fraction | hidden, biased - 1 + lowest_exponent<T>};
}

/// The number that parts make. They have to be as those of take_apart(), or the
/// mantissa has one bit more, which is alone.
template <class T>
constexpr T put_together(float_parts<T> parts, bool negative) noexcept {
#if HEADSTART_GCC == 10
  if (__builtin_is_constant_evaluated()) {
    const auto size = static_cast<T>(
        __builtin_scalbn(static_cast<double>(parts.mantissa), parts.exponent));
    return negative ? -size : size;
  }
#endif
  using bits = typename sized_integer<sizeof(T)>::without_sign;
  const auto biased = static_cast<uint64>(parts.exponent - lowest_exponent<T>);
  // The first bit of the mantissa adds 1 to the exponent, unless it is missing.
  const uint64 size =
      (biased << unsigned{mantissa_bits<T> - 1}) + parts.mantissa;
  const uint64 sign = negative ? 1 : 0;
  return detail::raw_bits<T>(
      static_cast<bits>(size | (sign << ((8 * sizeof(T)) - 1))));
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

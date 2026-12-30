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
/// How many bits are for the exponent.
template <class T>
inline constexpr int exponent_bits = (8 * int{sizeof(T)}) - mantissa_bits<T>;
/// How many exponents there are, with the one of 0 and that of infinity.
template <class T>
inline constexpr int exponent_count =
    static_cast<int>(1U << unsigned{exponent_bits<T>});
/// The exponent of the smallest numbers.
template <class T>
inline constexpr int lowest_exponent =
    3 - (exponent_count<T> / 2) - mantissa_bits<T>;
/// The exponent of infinity and NaN. That of the largest numbers is one less.
template <class T>
inline constexpr int infinite_exponent =
    lowest_exponent<T> - 2 + exponent_count<T>;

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
  using bits = typename sized_integer<sizeof(T)>::without_sign;
  return detail::raw_bits<bits>(value) >> ((8 * sizeof(T)) - 1) != 0;
#endif
}

#if HEADSTART_GCC == 10
/// take_apart() for a constant without __builtin_bit_cast.
template <class T>
constexpr float_parts<T> take_apart_slowly(T value) noexcept {
  const T size = detail::is_negative(value) ? -value : value;
  if (size != size || size == static_cast<T>(__builtin_huge_val())) {
    return {size != size ? 1ULL : 0ULL, infinite_exponent<T>};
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

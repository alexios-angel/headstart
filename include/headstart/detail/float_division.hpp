#ifndef HEADSTART_DETAIL_FLOAT_DIVISION_HPP
#define HEADSTART_DETAIL_FLOAT_DIVISION_HPP

#include "whole_parts.hpp"
#include "wide_functions.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// fmod, remainder and remquo of <cmath>, which are always exact.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// What is left of a division, and the last bits of its result.
template <class T> struct divided {
  T rest;
  uint64 quotient;
};

/// x / y for x >= y > 0, digit by digit, for a mantissa that leaves some of 64
/// bits unused.
template <class T> constexpr divided<T> divide_short(T x, T y) noexcept {
  const float_parts<T> top = detail::take_apart(x);
  const float_parts<T> bottom = detail::take_apart(y);
  uint64 quotient = top.mantissa / bottom.mantissa;
  uint64 rest = top.mantissa % bottom.mantissa;
  for (int left = top.exponent - bottom.exponent; left > 0;) {
    constexpr int most = 64 - mantissa_bits<T>;
    const auto bits = static_cast<unsigned>(left < most ? left : most);
    left -= most;
    rest <<= bits;
    quotient = (quotient << bits) + (rest / bottom.mantissa);
    rest %= bottom.mantissa;
  }
  return {detail::scale(static_cast<T>(rest), bottom.exponent), quotient};
}

/// The first bits of a number, without rounding. For the others there are
/// zeros.
template <int Words>
constexpr wide_float<Words> cut_bits(wide_float<Words> value,
                                     int bits) noexcept {
  for (int i = 0; i < Words; ++i) {
    const int left = bits - (64 * i);
    if (left < 64) {
      value.word[i] =
          left <= 0 ? 0
                    : value.word[i] >> static_cast<unsigned>(64 - left)
                                           << static_cast<unsigned>(64 - left);
    }
  }
  return value;
}

/// The same for longer ones. Each step finds 120 bits of the quotient. One that
/// is exact may come out a little too small, and then the next step finds the
/// missing 1.
template <class T> constexpr divided<T> divide_long(T x, T y) noexcept {
  wide_float<short_words<T>> rest = detail::widen<short_words<T>>(x);
  const wide_float<short_words<T>> divisor = detail::widen<short_words<T>>(y);
  const wide_float<short_words<T>> inverse = detail::inverse_root(divisor, 1);
  uint64 quotient = 0;
  while (!detail::is_smaller(rest, divisor)) {
    wide_float<short_words<T>> part = rest * inverse;
    part = detail::cut_bits(part, part.exponent < 120 ? part.exponent : 120);
    if (part.word[0] == 0) {
      part = wide_one<short_words<T>>;
    }
    // Its last bits, if it isn't so large that these are zeros.
    quotient += part.exponent < 256
                    ? detail::moved_word(part, 3, 256 - part.exponent)
                    : 0;
    rest = rest - part * divisor;
  }
  return {detail::nearest<T>(rest), quotient};
}

template <class T> constexpr divided<T> divide(T x, T y) noexcept {
  if (x < y) {
    return {x, 0};
  }
  if constexpr (mantissa_bits<T> < 64) {
    return detail::divide_short(x, y);
  } else {
    return detail::divide_long(x, y);
  }
}

template <class T> constexpr bool can_divide(T x, T y) noexcept {
  return detail::is_finite(x) && y != 0 && !detail::is_nan(y);
}

template <class T> constexpr T find_fmod(T x, T y) noexcept {
  if (!detail::can_divide(x, y)) {
    return not_a_number<T>;
  }
  const T rest = detail::divide(detail::absolute(x), detail::absolute(y)).rest;
  return detail::with_sign_of(rest, x);
}

/// The quotient is rounded to the nearest whole number, or to an even one. Its
/// last three bits and its sign go to `last_bits`.
template <class T>
constexpr T find_remainder(T x, T y, int *last_bits) noexcept {
  if (!detail::can_divide(x, y)) {
    *last_bits = 0;
    return not_a_number<T>;
  }
  const T size = detail::absolute(y);
  divided<T> result = detail::divide(detail::absolute(x), size);
  const T other = detail::is_finite(y) ? size - result.rest : size;
  const bool odd = result.quotient % 2 != 0;
  if (result.rest > other || (result.rest == other && odd)) {
    result.rest = -other;
    ++result.quotient;
  }
  const auto bits = static_cast<int>(result.quotient % 8);
  *last_bits = detail::is_negative(x) == detail::is_negative(y) ? bits : -bits;
  return detail::is_negative(x) ? -result.rest : result.rest;
}

template <class T> constexpr T find_remainder(T x, T y) noexcept {
  int last_bits = 0;
  return detail::find_remainder(x, y, &last_bits);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

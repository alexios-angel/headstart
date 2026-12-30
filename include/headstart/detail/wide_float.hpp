#ifndef HEADSTART_DETAIL_WIDE_FLOAT_HPP
#define HEADSTART_DETAIL_WIDE_FLOAT_HPP

#include "float_parts.hpp"
#include "wide_multiply.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Floating-point numbers with 256 bits or more. They are made of whole
/// numbers, so they give the same bits in a constant and at run time, on every
/// processor.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

template <class T>
inline constexpr T infinity = static_cast<T>(__builtin_huge_val());
template <class T>
inline constexpr T not_a_number = static_cast<T>(__builtin_nan(""));

/// How many words are enough for sums and rests, whatever T is. It takes a T so
/// that clang doesn't make functions of this size before anybody calls them.
template <class T> inline constexpr int short_words = 4;

/// The number 0.word[0]word[1]... * 2^exponent, where the first bit is a 1. Or
/// all words are 0, and so is the number.
template <int Words> struct wide_float {
  uint64 word[Words]{};
  int exponent = 0;
  bool negative = false;
};

/// a * b + c + d, which always fits.
constexpr wide_number multiply_add(uint64 a, uint64 b, uint64 c,
                                   uint64 d) noexcept {
#ifdef __SIZEOF_INT128__
  const uint128 sum = (static_cast<uint128>(a) * b) + c + d;
  return {static_cast<uint64>(sum >> 64U), static_cast<uint64>(sum)};
#else
  wide_number sum = detail::multiply_wide(a, b);
  sum.low += c;
  sum.high += sum.low < c ? 1 : 0;
  sum.low += d;
  sum.high += sum.low < d ? 1 : 0;
  return sum;
#endif
}

/// The number 0.words * 2^exponent, moved to the left until its first bit is
/// a 1. What doesn't fit then is cut off.
template <int Words, int Size>
constexpr wide_float<Words> normalize(const uint64 (&words)[Size], int exponent,
                                      bool negative) noexcept {
  wide_float<Words> result;
  int first = 0;
  while (first < Size && words[first] == 0) {
    ++first;
  }
  if (first == Size) {
    return result;
  }
  const auto shift = static_cast<unsigned>(detail::leading_zeros(words[first]));
  for (int i = 0; i < Words && first + i < Size; ++i) {
    const uint64 next = first + i + 1 < Size ? words[first + i + 1] : 0;
    result.word[i] =
        (words[first + i] << shift) | (next >> 1U >> (63U - shift));
  }
  result.exponent = exponent - (64 * first) - static_cast<int>(shift);
  result.negative = negative;
  return result;
}

/// (high * 2^64 + low) * 2^exponent
template <int Words>
constexpr wide_float<Words> make_wide(uint64 high, uint64 low, int exponent,
                                      bool negative = false) noexcept {
  const uint64 words[2] = {high, low};
  return detail::normalize<Words>(words, exponent + 128, negative);
}
template <int Words> constexpr wide_float<Words> make_wide(int value) noexcept {
  const bool negative = value < 0;
  const auto size = static_cast<uint64>(negative ? -value : value);
  return detail::make_wide<Words>(0, size, 0, negative);
}
template <int Words>
inline constexpr wide_float<Words> wide_one = detail::make_wide<Words>(1);

template <int Words>
constexpr wide_float<Words> operator-(wide_float<Words> value) noexcept {
  value.negative = !value.negative;
  return value;
}

template <int Words>
constexpr wide_float<Words> operator*(const wide_float<Words> &a,
                                      const wide_float<Words> &b) noexcept {
  uint64 product[Words + 2]{};
  for (int i = Words - 1; i >= 0; --i) {
    uint64 carry = 0;
    // What lies further to the right is too small to matter.
    for (int j = i == 0 ? Words - 1 : Words - i; j >= 0; --j) {
      const wide_number part =
          detail::multiply_add(a.word[i], b.word[j], product[i + j + 1], carry);
      product[i + j + 1] = part.low;
      carry = part.high;
    }
    product[i] = carry;
  }
  return detail::normalize<Words>(product, a.exponent + b.exponent,
                                  a.negative != b.negative);
}

template <int Words>
constexpr wide_float<Words> operator*(const wide_float<Words> &a,
                                      int with) noexcept {
  const auto factor = static_cast<unsigned>(with < 0 ? -with : with);
  uint64 product[Words + 1]{};
  uint64 carry = 0;
  for (int i = Words - 1; i >= 0; --i) {
    const wide_number part = detail::multiply_add(a.word[i], factor, 0, carry);
    product[i + 1] = part.low;
    carry = part.high;
  }
  product[0] = carry;
  return detail::normalize<Words>(product, a.exponent + 64,
                                  a.negative != (with < 0));
}

/// Long division by a positive number, with digits of 32 bits.
template <int Words>
constexpr wide_float<Words> operator/(const wide_float<Words> &a,
                                      int by) noexcept {
  const auto divisor = static_cast<unsigned>(by);
  uint64 quotient[Words + 1]{};
  uint64 rest = 0;
  for (int i = 0; i <= Words; ++i) {
    const uint64 word = i < Words ? a.word[i] : 0;
    const uint64 upper = (rest << 32U) | (word >> 32U);
    const uint64 lower = ((upper % divisor) << 32U) | (word & 0xffffffff);
    quotient[i] = ((upper / divisor) << 32U) | (lower / divisor);
    rest = lower % divisor;
  }
  return detail::normalize<Words>(quotient, a.exponent, a.negative);
}

/// The word at a place after the number was moved to the right.
template <int Words>
constexpr uint64 moved_word(const wide_float<Words> &value, int place,
                            int distance) noexcept {
  const int from = place - (distance / 64);
  const auto shift = static_cast<unsigned>(distance % 64);
  const uint64 left = from > 0 && from <= Words ? value.word[from - 1] : 0;
  const uint64 here = from >= 0 && from < Words ? value.word[from] : 0;
  return (left << 1U << (63U - shift)) | (here >> shift);
}

/// Whether a is closer to 0 than b.
template <int Words>
constexpr bool is_smaller(const wide_float<Words> &a,
                          const wide_float<Words> &b) noexcept {
  if (a.word[0] == 0 || b.word[0] == 0 || a.exponent != b.exponent) {
    return b.word[0] != 0 && (a.word[0] == 0 || a.exponent < b.exponent);
  }
  int i = 0;
  while (i < Words - 1 && a.word[i] == b.word[i]) {
    ++i;
  }
  return a.word[i] < b.word[i];
}

template <int Words>
constexpr wide_float<Words> operator+(const wide_float<Words> &a,
                                      const wide_float<Words> &b) noexcept {
  if (detail::is_smaller(a, b)) {
    return b + a;
  }
  if (b.word[0] == 0) {
    return a;
  }
  // a - b is a + ~b + 1.
  const uint64 flip = a.negative != b.negative ? ~uint64{0} : 0;
  uint64 carry = flip & 1U;
  uint64 sum[Words + 2]{};
  for (int i = Words; i >= 0; --i) {
    const uint64 left = i < Words ? a.word[i] : 0;
    const uint64 right =
        detail::moved_word(b, i, a.exponent - b.exponent) ^ flip;
    sum[i + 1] = left + right + carry;
    carry = sum[i + 1] < left || (carry != 0 && right == ~uint64{0}) ? 1 : 0;
  }
  sum[0] = flip == 0 ? carry : 0;
  return detail::normalize<Words>(sum, a.exponent + 64, a.negative);
}
template <int Words>
constexpr wide_float<Words> operator-(const wide_float<Words> &a,
                                      const wide_float<Words> &b) noexcept {
  return a + -b;
}

/// The first bits of a number, rounded to the nearest, or in the middle to the
/// even one. For the others there are zeros.
template <int Words>
constexpr wide_float<Words> round_bits(wide_float<Words> value,
                                       int bits) noexcept {
  const int last = bits / 64;
  const uint64 half = uint64{1} << static_cast<unsigned>(63 - (bits % 64));
  // One half more, and what is behind can be cut off.
  uint64 carry = half;
  for (int i = last; i >= 0; --i) {
    value.word[i] += carry;
    carry = value.word[i] < carry ? 1 : 0;
  }
  uint64 rest = value.word[last] & (half | (half - 1));
  value.word[last] -= rest;
  for (int i = last + 1; i < Words; ++i) {
    rest |= value.word[i];
    value.word[i] = 0;
  }
  if (rest == 0) {
    // It was in the middle, and an odd one is one too large now.
    if (bits == 0) {
      carry = 0;
    } else {
      value.word[(bits - 1) / 64] &=
          ~(uint64{1} << static_cast<unsigned>(63 - ((bits - 1) % 64)));
    }
  }
  if (carry != 0) {
    value.word[0] = uint64{1} << 63U;
    ++value.exponent;
  }
  return value;
}

/// 2^(2^i), as far as a long double goes.
template <class T> struct powers_of_two {
  constexpr powers_of_two() noexcept {
    for (int i = 1; i < 14; ++i) {
      power[i] = power[i - 1] * power[i - 1];
    }
  }

  T power[14] = {2};
};

/// The bits of a finite number that has more than 53, by calculating.
template <int Words, class T>
constexpr wide_float<Words> widen_long(T value) noexcept {
  constexpr powers_of_two<T> table;
  constexpr T first = static_cast<T>(uint64{1} << 63U);
  T size = value < 0 ? -value : value;
  if (size == 0) {
    return {};
  }
  int exponent = 0;
  for (int i = 13; i >= 0; --i) {
    const int step = static_cast<int>(1U << static_cast<unsigned>(i));
    for (; size >= table.power[i]; exponent += step) {
      size /= table.power[i];
    }
    for (; size * table.power[i] < 2; exponent -= step) {
      size *= table.power[i];
    }
  }
  const auto high = static_cast<uint64>(size * first);
  const T rest = (size * first) - static_cast<T>(high);
  return detail::make_wide<Words>(high, static_cast<uint64>(rest * first * 2),
                                  exponent - 127, value < 0);
}

/// A finite number with more bits.
template <int Words, class T>
constexpr wide_float<Words> widen(T value) noexcept {
  if constexpr (is_pair<T>) {
    const auto high = static_cast<double>(value);
    return detail::widen<Words>(high) +
           detail::widen<Words>(static_cast<double>(value - high));
  } else if constexpr (mantissa_bits<T> > 53) {
    return detail::widen_long<Words>(value);
  } else {
    const float_parts<T> parts = detail::take_apart(value);
    return detail::make_wide<Words>(0, parts.mantissa, parts.exponent,
                                    detail::is_negative(value));
  }
}

/// The T that a number is. It must have the bits for it.
template <class T, int Words>
constexpr T narrow_long(const wide_float<Words> &value) noexcept {
  constexpr powers_of_two<T> table;
  constexpr T first = static_cast<T>(uint64{1} << 63U);
  T size = static_cast<T>(value.word[1]) / first / 2;
  size = (size + static_cast<T>(value.word[0])) / first / 2;
  int exponent = value.exponent;
  for (int i = 13; i >= 0; --i) {
    const int step = static_cast<int>(1U << static_cast<unsigned>(i));
    for (; exponent >= step; exponent -= step) {
      size *= table.power[i];
    }
    for (; exponent <= -step; exponent += step) {
      size /= table.power[i];
    }
  }
  return value.negative ? -size : size;
}

/// The T that is nearest to a number, and of two the even one.
template <class T, int Words>
constexpr T nearest(wide_float<Words> value) noexcept;

/// The T that a number is. It must have the bits for it.
template <class T, int Words>
constexpr T narrow(const wide_float<Words> &value) noexcept {
  if constexpr (is_pair<T>) {
    const auto high = detail::nearest<double>(value);
    const auto rest = value - detail::widen<Words>(high);
    return high == infinity<double> || high == -infinity<double>
               ? static_cast<T>(high)
               : static_cast<T>(high) + detail::nearest<double>(rest);
  } else if constexpr (mantissa_bits<T> > 53) {
    return detail::narrow_long<T>(value);
  } else {
    const int room = value.exponent - lowest_exponent<T>;
    const int bits = room < mantissa_bits<T> ? room : mantissa_bits<T>;
    return detail::put_together<T>(
        {
            value.word[0] >> static_cast<unsigned>(64 - bits),
            value.exponent - bits,
        },
        value.negative);
  }
}

template <class T, int Words>
constexpr T nearest(wide_float<Words> value) noexcept {
  const int room = value.exponent - lowest_exponent<T>;
  if (room >= 0) {
    value = detail::round_bits(
        value, room < mantissa_bits<T> ? room : mantissa_bits<T>);
  }
  if (value.word[0] == 0 || room < 0) {
    return value.negative ? -T(0) : T(0);
  }
  if (value.exponent >= infinite_exponent<T> + mantissa_bits<T>) {
    return value.negative ? -infinity<T> : infinity<T>;
  }
  return detail::narrow<T>(value);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

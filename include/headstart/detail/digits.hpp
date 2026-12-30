#ifndef HEADSTART_DETAIL_DIGITS_HPP
#define HEADSTART_DETAIL_DIGITS_HPP

#include "arithmetic.hpp"
#include "bits.hpp"
#include "blocks.hpp"
#include "wide_multiply.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Whole numbers as decimal digits and back, for everything that writes or
/// reads numbers.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Two digits for each number below 100.
inline constexpr char digit_pairs[] =
    "0001020304050607080910111213141516171819"
    "2021222324252627282930313233343536373839"
    "4041424344454647484950515253545556575859"
    "6061626364656667686970717273747576777879"
    "8081828384858687888990919293949596979899";
/// The same without zeros in front, for the beginning of a number: "7 ".
inline constexpr char leading_pairs[] =
    "0 1 2 3 4 5 6 7 8 9 10111213141516171819"
    "2021222324252627282930313233343536373839"
    "4041424344454647484950515253545556575859"
    "6061626364656667686970717273747576777879"
    "8081828384858687888990919293949596979899";

/// 10 to the power of the index, as far as 64 bits go.
inline constexpr uint64 powers_of_10[] = {
    1,
    10,
    100,
    1000,
    10000,
    100000,
    1000000,
    10000000,
    100000000,
    1000000000,
    10000000000,
    100000000000,
    1000000000000,
    10000000000000,
    100000000000000,
    1000000000000000,
    10000000000000000,
    100000000000000000,
    1000000000000000000,
    10000000000000000000ULL,
};

/// How many digits a number has. 0 has one.
template <class T> constexpr int count_digits(T number) noexcept {
  if constexpr (sizeof(T) > 8) {
    if (number >> 64U != 0) {
      return 19 + detail::count_digits(number / powers_of_10[19]);
    }
  }
  const auto value = static_cast<uint64>(number);
  // 1233 / 4096 is a little more than log10(2), so this is right or one less.
  const int guess = ((64 - detail::leading_zeros(value | 1U)) * 1233) / 4096;
  return guess + ((value | 1U) >= powers_of_10[guess] ? 1 : 0);
}

/// Copies two characters.
constexpr void copy_pair(char *to, const char *from) noexcept {
  if (!__builtin_is_constant_evaluated()) {
    detail::copy_bytes(to, from, 2);
    return;
  }
  to[0] = from[0];
  to[1] = from[1];
}

/// Writes 2 * Pairs digits from a fraction of 2^64: each product with 100 has
/// the next two in its upper half.
template <unsigned Pairs>
constexpr char *write_fraction(char *to, uint64 fraction) noexcept {
  if constexpr (Pairs == 0) {
    return to;
  } else {
    const wide_number next = detail::multiply_wide(fraction, 100);
    detail::copy_pair(to, digit_pairs + (2 * next.high));
    return detail::write_fraction<Pairs - 1>(to + 2, next.low);
  }
}

/// value / 100^Pairs, with the remainder as a fraction of 2^64. It is a little
/// too large, but by less than the last digit as long as value < 2^34.
template <unsigned Pairs>
constexpr wide_number split_pairs(uint64 value) noexcept {
  constexpr uint64 inverse = (~uint64{0} / powers_of_10[size_t{2} * Pairs]) + 1;
  return detail::multiply_wide(value, inverse);
}
/// Writes a number of 2 * Pairs + 1 or + 2 digits.
template <unsigned Pairs>
constexpr char *write_pairs(char *to, uint64 value) noexcept {
  const wide_number parts = detail::split_pairs<Pairs>(value);
  detail::copy_pair(to, leading_pairs + (2 * parts.high));
  return detail::write_fraction<Pairs>(to + (parts.high < 10 ? 1 : 2),
                                       parts.low);
}
/// Writes 2 * Pairs + 2 digits, with zeros in front.
template <unsigned Pairs>
constexpr char *write_all_pairs(char *to, uint64 value) noexcept {
  const wide_number parts = detail::split_pairs<Pairs>(value);
  detail::copy_pair(to, digit_pairs + (2 * parts.high));
  return detail::write_fraction<Pairs>(to + 2, parts.low);
}

/// Writes a number below 10^10. As a template it makes the functions for pairs
/// only if somebody calls it.
template <class Char>
HEADSTART_ALWAYS_INLINE constexpr Char *
write_small_number(Char *to, uint64 value) noexcept {
  if (value < 100) {
    if (value < 10) {
      *to = static_cast<char>('0' + value);
      return to + 1;
    }
    detail::copy_pair(to, digit_pairs + (2 * value));
    return to + 2;
  }
  if (value < 10000) {
    return detail::write_pairs<1>(to, value);
  }
  if (value < 1000000) {
    return detail::write_pairs<2>(to, value);
  }
  if (value < 100000000) {
    return detail::write_pairs<3>(to, value);
  }
  return detail::write_pairs<4>(to, value);
}

/// Two digits of base 16 for each number below 256.
inline constexpr char hex_pairs[] =
    "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f"
    "202122232425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f"
    "404142434445464748494a4b4c4d4e4f505152535455565758595a5b5c5d5e5f"
    "606162636465666768696a6b6c6d6e6f707172737475767778797a7b7c7d7e7f"
    "808182838485868788898a8b8c8d8e8f909192939495969798999a9b9c9d9e9f"
    "a0a1a2a3a4a5a6a7a8a9aaabacadaeafb0b1b2b3b4b5b6b7b8b9babbbcbdbebf"
    "c0c1c2c3c4c5c6c7c8c9cacbcccdcecfd0d1d2d3d4d5d6d7d8d9dadbdcdddedf"
    "e0e1e2e3e4e5e6e7e8e9eaebecedeeeff0f1f2f3f4f5f6f7f8f9fafbfcfdfeff";

/// Writes the last 2 * Pairs digits of a number in base 16.
template <unsigned Pairs>
constexpr char *write_hex_pairs(char *to, uint64 value) noexcept {
  if constexpr (Pairs == 0) {
    return to;
  } else {
    detail::copy_pair(to, hex_pairs +
                              (2 * ((value >> (8U * (Pairs - 1U))) & 255U)));
    return detail::write_hex_pairs<Pairs - 1>(to + 2, value);
  }
}
/// Writes a number of 2 * Pairs + 1 or + 2 digits of base 16.
template <unsigned Pairs>
constexpr char *write_few_hex_pairs(char *to, uint64 value) noexcept {
  const uint64 top = value >> (8U * Pairs);
  // Without its zero, the first pair is a digit and something that the next
  // pair replaces.
  const int skip = top < 16 ? 1 : 0;
  detail::copy_pair(to, hex_pairs + (2 * top) + skip);
  return detail::write_hex_pairs<Pairs>(to + 2 - skip, value);
}
/// Writes a number in base 16, and gives the place behind it.
template <class T, class Char>
constexpr Char *write_hex(Char *to, T value) noexcept {
  if (value < 0x100) {
    const auto low = static_cast<size_t>(value);
    if (low < 16) {
      *to = hex_pairs[(2 * low) + 1];
      return to + 1;
    }
    detail::copy_pair(to, hex_pairs + (2 * low));
    return to + 2;
  }
  if (value < 0x10000) {
    return detail::write_few_hex_pairs<1>(to, static_cast<uint64>(value));
  }
  if (value < 0x1000000) {
    return detail::write_few_hex_pairs<2>(to, static_cast<uint64>(value));
  }
  if constexpr (sizeof(T) > 4) {
    if (value > 0xffffffff) {
      to = detail::write_hex(to, value >> 32U);
      return detail::write_hex_pairs<4>(to, static_cast<uint64>(value));
    }
  }
  return detail::write_few_hex_pairs<3>(to, static_cast<uint64>(value));
}

/// Writes a number in the fewest steps, which is what counts in a constant.
template <class T> constexpr char *write_slowly(char *to, T value) noexcept {
  int length = 1;
  for (T rest = value; rest > 9; rest /= 10) {
    ++length;
  }
  for (int i = length - 1; i >= 0; --i) {
    to[i] = static_cast<char>('0' + static_cast<int>(value % 10));
    value /= 10;
  }
  return to + length;
}

/// Writes a number, and gives the place behind it. It needs 20 characters at
/// most, 39 for a type of 128 bits, and touches none behind the number.
template <class T> constexpr char *write_number(char *to, T value) noexcept {
  if (__builtin_is_constant_evaluated()) {
    return detail::write_slowly(to, value);
  }
  if constexpr (sizeof(T) <= 4) {
    return detail::write_small_number(to, value);
  } else {
    constexpr uint64 half = 10000000000; // of the digits of 64 bits
    if (value < half) {
      return detail::write_small_number(to, static_cast<uint64>(value));
    }
    if constexpr (sizeof(T) <= 8) {
      to = detail::write_small_number(to, value / half);
    } else {
      to = detail::write_number(to, value / half);
    }
    return detail::write_all_pairs<4>(to, static_cast<uint64>(value % half));
  }
}

/// The value of each character as a digit. '$' is 36, and no digit of any base.
inline constexpr char digit_values[] =
    "$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$\0\1\2\3\4\5\6\7\10\11"
    "$$$$$$$\12\13\14\15\16\17\20\21\22\23\24\25\26\27\30\31\32\33\34\35\36"
    "\37\40\41\42\43$$$$$$\12\13\14\15\16\17\20\21\22\23\24\25\26\27\30\31"
    "\32\33\34\35\36\37\40\41\42\43$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$"
    "$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$"
    "$$$$$$$$$$$$$$$$$$$$$$$";

template <class Char> constexpr unsigned digit_value(Char letter) noexcept {
  const auto code =
      static_cast<typename sized_integer<sizeof(Char)>::without_sign>(letter);
  if constexpr (sizeof(Char) > 1) {
    if (code > 255) {
      return 36;
    }
  }
  return static_cast<unsigned>(digit_values[code]);
}

/// What was read: the number, the place behind it, and whether it was too
/// large for its type.
template <class T> struct number_read {
  const char *end;
  T value;
  bool overflow;
};

/// Appends digits: value * factor + more. True if that is too much for T.
template <class T>
constexpr bool append_digits(T &value, uint64 factor, uint64 more) noexcept {
  if constexpr (sizeof(T) == 8) {
    const wide_number all = detail::multiply_wide(value, factor);
    value = all.low + more;
    return all.high != 0 || value < more;
  } else {
    const T low = (static_cast<T>(static_cast<uint64>(value)) * factor) + more;
    const T high = ((value >> 64U) * factor) + (low >> 64U);
    value = (high << 64U) | static_cast<uint64>(low);
    return (high >> 64U) != 0;
  }
}

/// '0' in each byte of a word.
inline constexpr uint64 zero_digits = 0x3030303030303030;

/// Eight characters as one number, the first one in its lowest byte.
constexpr uint64 load_word(const char *from) noexcept {
  uint64 word = 0;
  if (__builtin_is_constant_evaluated()) {
    for (int i = 7; i >= 0; --i) {
      word = (word << 8U) | (static_cast<uint64>(from[i]) & 255U);
    }
    return word;
  }
  detail::copy_bytes(&word, from, 8);
  return HEADSTART_BIG_ENDIAN ? detail::swap_bytes(word) : word;
}
/// The same with four characters.
inline uint64 load_half(const char *from) noexcept {
  unsigned half = 0;
  detail::copy_bytes(&half, from, 4);
  return HEADSTART_BIG_ENDIAN ? detail::swap_bytes(uint64{half} << 32U) : half;
}
/// The opposite of load_word(), also for fewer characters.
template <size_t Count = 8>
inline void store_word(char *to, uint64 word) noexcept {
  word = HEADSTART_BIG_ENDIAN ? detail::swap_bytes(word) : word;
  detail::copy_bytes(to, &word, Count);
}
/// How many digits a word begins with, times 8. Each byte has the bits of '0'
/// taken away, so that digits are below 10.
constexpr int count_digit_bits(uint64 word) noexcept {
  const uint64 others =
      ((word + 0x7676767676767676) | word) & 0x8080808080808080;
  return others == 0 ? 64 : detail::trailing_zeros(others) / 8 * 8;
}
/// The number that eight digits make, the first one in the lowest byte. First
/// neighbours become numbers below 100, then all four are weighed at once.
constexpr uint64 join_digits(uint64 word) noexcept {
  constexpr uint64 mask = 0x000000ff000000ff;
  word = (word * 10) + (word >> 8U);
  return (((word & mask) * (100 + (1000000ULL << 32U))) +
          (((word >> 16U) & mask) * (1 + (10000ULL << 32U)))) >>
         32U;
}

/// The same with the first digits only, which have so many bits.
constexpr uint64 join_some_digits(uint64 word, int bits) noexcept {
  return bits == 0
             ? 0
             : detail::join_digits(word << static_cast<unsigned>(64 - bits));
}

/// The opposite of join_digits(), for a value below 10^8. It becomes two
/// numbers below 10^4, then four below 100, then the digits. Each time a
/// multiplication divides, with a factor that is right for all values that
/// there can be.
constexpr uint64 spread_digits(uint64 value) noexcept {
  const uint64 upper = (value * 109951163) >> 40U; // value / 10^4
  value = (value << 32U) - (upper * ((10000ULL << 32U) - 1));
  const uint64 hundreds = ((value * 10486) >> 20U) & 0x0000007f0000007fULL;
  value = (value << 16U) - (hundreds * ((100U << 16U) - 1));
  const uint64 tens = ((value * 103) >> 10U) & 0x000f000f000f000fULL;
  return (value << 8U) - (tens * ((10U << 8U) - 1));
}

/// Reads digits as far as they go. There must be less than 20.
constexpr number_read<uint64> read_few_digits(const char *at,
                                              const char *end) noexcept {
  const ptrdiff_t count = end - at;
  ptrdiff_t i = 0;
  uint64 value = 0;
  for (; i != count; ++i) {
    const unsigned digit = static_cast<unsigned char>(at[i]) - unsigned{'0'};
    if (digit > 9) {
      break;
    }
    value = (value * 10) + digit;
  }
  return {at + i, value, false};
}

/// Reads digits as far as they go.
template <class T>
constexpr number_read<T> read_digits(const char *at, const char *end) noexcept {
  // Short texts are read faster one by one.
  if (end - at < 16) {
    const number_read<uint64> few = detail::read_few_digits(at, end);
    return {few.end, few.value, false};
  }
  number_read<T> all{at, 0, false};
  while (!__builtin_is_constant_evaluated() && end - all.end >= 8) {
    const uint64 word = detail::load_word(all.end) ^ zero_digits;
    const int bits = detail::count_digit_bits(word);
    if (bits == 0) {
      return all;
    }
    all.end += bits / 8;
    all.overflow |= detail::append_digits(
        all.value, powers_of_10[bits / 8],
        detail::join_digits(word << static_cast<unsigned>(64 - bits)));
    if (bits != 64) {
      return all;
    }
  }
  const char *stop = all.end;
  while (all.end == stop && stop != end) {
    stop = end - stop > 19 ? stop + 19 : end;
    const number_read<uint64> few = detail::read_few_digits(all.end, stop);
    all.overflow |= detail::append_digits(
        all.value, powers_of_10[few.end - all.end], few.value);
    all.end = few.end;
  }
  return all;
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

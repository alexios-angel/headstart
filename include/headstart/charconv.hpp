#ifndef HEADSTART_CHARCONV_HPP
#define HEADSTART_CHARCONV_HPP

#include "detail/arithmetic.hpp"
#include "detail/digits.hpp"
#include "detail/errc.hpp"
#include "detail/raise.hpp"
#include "detail/read_float.hpp"
#include "detail/write_float.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Numbers as text and text as numbers, without a locale.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Where a text that was written ends, or why it wasn't.
struct to_chars_result {
  char *ptr;
  errc ec;

  /// Whether all went well.
  constexpr explicit operator bool() const noexcept {
    return static_cast<int>(ec) == 0;
  }
  [[nodiscard]] friend constexpr bool
  operator==(const to_chars_result &a, const to_chars_result &b) noexcept {
    return a.ptr == b.ptr && static_cast<int>(a.ec) == static_cast<int>(b.ec);
  }
  [[nodiscard]] friend constexpr bool
  operator!=(const to_chars_result &a, const to_chars_result &b) noexcept {
    return !(a == b);
  }
};

/// Where the text of a number ends, or why there is none.
struct from_chars_result {
  const char *ptr;
  errc ec;

  /// Whether all went well.
  constexpr explicit operator bool() const noexcept {
    return static_cast<int>(ec) == 0;
  }
  [[nodiscard]] friend constexpr bool
  operator==(const from_chars_result &a, const from_chars_result &b) noexcept {
    return a.ptr == b.ptr && static_cast<int>(a.ec) == static_cast<int>(b.ec);
  }
  [[nodiscard]] friend constexpr bool
  operator!=(const from_chars_result &a, const from_chars_result &b) noexcept {
    return !(a == b);
  }
};

namespace detail {

/// The whole numbers that have a text: neither bool nor a type of characters
/// but char.
template <class T>
inline constexpr bool is_plain_integer =
    is_one_of<T, char, signed char, unsigned char, short, unsigned short, int,
#ifdef __SIZEOF_INT128__
              int128, uint128,
#endif
              unsigned, long, unsigned long, long long, unsigned long long>;

/// Numbers are read with 64 bits, or with 128.
#ifdef __SIZEOF_INT128__
template <class T>
using wide_enough = conditional_t<(sizeof(T) > 8), uint128, uint64>;
#else
template <class T> using wide_enough = uint64;
#endif
/// They are written with 32 bits where these are enough, which is faster.
template <class T>
using narrow_enough = conditional_t<(sizeof(T) > 4), wide_enough<T>, unsigned>;

/// The largest value of a type, as a number without a sign.
template <class T>
inline constexpr wide_enough<T> largest_value =
    static_cast<wide_enough<T>>(static_cast<wide_enough<T>>(-1) >>
                                (8 * (sizeof(wide_enough<T>) - sizeof(T)))) >>
    (has_sign<T> ? 1 : 0);

/// How many bits a number has. 0 has one.
template <class T> constexpr int count_bits(T value) noexcept {
  if constexpr (sizeof(T) > 8) {
    if (value >> 64U != 0) {
      return 128 - detail::leading_zeros(static_cast<uint64>(value >> 64U));
    }
  }
  return 64 - detail::leading_zeros(static_cast<uint64>(value) | 1U);
}

/// Writes a number in decimal digits, or in those of base 16.
template <int Base, class T>
constexpr to_chars_result write_pairwise(char *first, char *last, T value,
                                         bool negative) noexcept {
  // The digits are only counted if there could be too many.
  constexpr int longest = sizeof(T) > 8 ? 40 : 20;
  if (last - first < longest) {
    const int length = Base == 10 ? detail::count_digits(value)
                                  : (detail::count_bits(value) + 3) / 4;
    if (last - first < length + (negative ? 1 : 0)) {
      return {last, errc::value_too_large};
    }
  }
  if (negative) {
    *first++ = '-';
  }
  if constexpr (Base == 10) {
    return {detail::write_number(first, value), no_error};
  } else {
    return {detail::write_hex(first, value), no_error};
  }
}

/// A digit as a character.
template <unsigned LargestBase>
constexpr char digit_letter(unsigned value) noexcept {
  if constexpr (LargestBase <= 10) {
    return static_cast<char>('0' + value);
  } else {
    return "0123456789abcdefghijklmnopqrstuvwxyz"[value];
  }
}

/// Writes a number from its last digit on, two at a time. A base that is an
/// integral_constant needs no division.
template <unsigned LargestBase = 36, class T, class Base>
constexpr to_chars_result write_backwards(char *first, char *last, T value,
                                          bool negative, int length,
                                          Base base) noexcept {
  if (last - first < length + (negative ? 1 : 0)) {
    return {last, errc::value_too_large};
  }
  if (negative) {
    *first++ = '-';
  }
  char *at = first + length;
  while (value >= base * base) {
    const auto pair = static_cast<unsigned>(value % (base * base));
    value /= base * base;
    at -= 2;
    at[1] = detail::digit_letter<LargestBase>(pair % base);
    at[0] = detail::digit_letter<LargestBase>(pair / base);
  }
  auto rest = static_cast<unsigned>(value);
  if (rest >= base) {
    first[1] = detail::digit_letter<LargestBase>(rest % base);
    rest /= base;
  }
  *first = detail::digit_letter<LargestBase>(rest);
  return {first + length, no_error};
}

/// Writes a number in a base that is a power of two: each digit is some of its
/// bits.
template <unsigned Bits, class T>
constexpr to_chars_result write_bits(char *first, char *last, T value,
                                     bool negative) noexcept {
  return detail::write_backwards<(1U << Bits)>(
      first, last, value, negative,
      (detail::count_bits(value) + int{Bits} - 1) / int{Bits},
      integral_constant<unsigned, (1U << Bits)>());
}

/// Writes a number in any other base.
template <class T>
constexpr to_chars_result write_in_base(char *first, char *last, T value,
                                        bool negative, unsigned base) noexcept {
  int length = 1;
  for (wide_enough<T> power = base; value >= power;) {
    ++length;
    if (detail::append_digits(power, base, 0)) {
      break;
    }
  }
  return detail::write_backwards(first, last, value, negative, length, base);
}

/// Writes a number in any base but 10 and 16.
template <class T>
constexpr to_chars_result write_whole(char *first, char *last, T value,
                                      bool negative, int base) noexcept {
  switch (base) {
  case 2:
    return detail::write_bits<1>(first, last, value, negative);
  case 4:
    return detail::write_bits<2>(first, last, value, negative);
  case 8:
    return detail::write_bits<3>(first, last, value, negative);
  case 32:
    return detail::write_bits<5>(first, last, value, negative);
  default:
    return detail::write_in_base(first, last, value, negative,
                                 static_cast<unsigned>(base));
  }
}

/// How many digits of a base always fit into 64 bits, from base 2 on.
inline constexpr char sure_digits[] =
    "\100\50\40\33\30\26\25\24\23\22\21\21\20\20\20\17\17\17\16\16\16\16\15\15"
    "\15\15\15\15\15\14\14\14\14\14\14";

/// Reads digits of any base as far as they go. There must be so few that they
/// always fit.
constexpr number_read<uint64> read_few_in_base(const char *at, const char *end,
                                               unsigned base) noexcept {
  uint64 value = 0;
  for (; at != end; ++at) {
    const unsigned digit = detail::digit_value(*at);
    if (digit >= base) {
      break;
    }
    value = (value * base) + digit;
  }
  return {at, value, false};
}

/// Reads digits of any base as far as they go.
template <class T>
constexpr number_read<T> read_in_base(const char *at, const char *end,
                                      unsigned base) noexcept {
  const int sure = static_cast<unsigned char>(sure_digits[base - 2]);
  const char *const stop = end - at > sure ? at + sure : end;
  const number_read<uint64> few = detail::read_few_in_base(at, stop, base);
  number_read<T> all{few.end, few.value, false};
  if (few.end != stop) {
    return all;
  }
  for (; all.end != end; ++all.end) {
    const unsigned digit = detail::digit_value(*all.end);
    if (digit >= base) {
      break;
    }
    all.overflow |= detail::append_digits(all.value, base, digit);
  }
  return all;
}

} // namespace detail

/// Writes a whole number. The text gets no zero at its end, and `ptr` is the
/// place behind it.
template <class T, enable_if_t<detail::is_plain_integer<T>, int> = 0>
constexpr to_chars_result to_chars(char *first, char *last, T value,
                                   int base = 10) {
  HEADSTART_EXPECT(base >= 2 && base <= 36, "the base isn't from 2 to 36");
  using number = detail::narrow_enough<T>;
  bool negative = false;
  if constexpr (detail::has_sign<T>) {
    negative = value < 0;
  }
  const number size =
      negative ? 0 - static_cast<number>(value) : static_cast<number>(value);
  if (base == 10) {
    return detail::write_pairwise<10>(first, last, size, negative);
  }
  if (base == 16) {
    return detail::write_pairwise<16>(first, last, size, negative);
  }
  return detail::write_whole(first, last, size, negative, base);
}
to_chars_result to_chars(char *, char *, bool, int = 10) = delete;

namespace detail {
template <class T>
HEADSTART_ALWAYS_INLINE constexpr to_chars_result
to_float_chars(char *first, char *last, T value, chars_format format,
               int precision) noexcept {
  char *const end = detail::write_float(first, last, value, format, precision);
  if (end == nullptr) {
    return {last, errc::value_too_large};
  }
  return {end, no_error};
}
/// The type T, but a compiler doesn't know it before the template is used. So
/// it doesn't make the functions for it either.
template <int Never, class T> using when_used = enable_if_t<Never == 0, T>;
/// A negative precision is as none for printf(): 6 digits, and in base 16 as
/// many as there are.
constexpr int real_precision(chars_format format, int precision) noexcept {
  return precision < 0 && static_cast<int>(format) != 4 ? 6 : precision;
}
} // namespace detail

/// Writes a floating-point number with the fewest digits from which
/// from_chars() makes the same number again: with an exponent if that is
/// shorter, and without one otherwise.
template <int Never = 0>
constexpr to_chars_result to_chars(char *first, char *last, float value) {
  return detail::to_float_chars<detail::when_used<Never, float>>(
      first, last, value, detail::no_format, -1);
}
template <int Never = 0>
constexpr to_chars_result to_chars(char *first, char *last, double value) {
  return detail::to_float_chars<detail::when_used<Never, double>>(
      first, last, value, detail::no_format, -1);
}
/// The same in one form. The general one has an exponent if the number is below
/// 0.0001 or from a million on.
template <int Never = 0>
constexpr to_chars_result to_chars(char *first, char *last, float value,
                                   chars_format format) {
  return detail::to_float_chars<detail::when_used<Never, float>>(
      first, last, value, format, -1);
}
template <int Never = 0>
constexpr to_chars_result to_chars(char *first, char *last, double value,
                                   chars_format format) {
  return detail::to_float_chars<detail::when_used<Never, double>>(
      first, last, value, format, -1);
}
/// Writes a floating-point number as printf() does it with this precision: the
/// nearest number with so many digits, and to an even last one in the middle.
/// A negative precision counts as 6, and in base 16 as none.
template <int Never = 0>
constexpr to_chars_result to_chars(char *first, char *last, float value,
                                   chars_format format, int precision) {
  return detail::to_float_chars<detail::when_used<Never, float>>(
      first, last, value, format, detail::real_precision(format, precision));
}
template <int Never = 0>
constexpr to_chars_result to_chars(char *first, char *last, double value,
                                   chars_format format, int precision) {
  return detail::to_float_chars<detail::when_used<Never, double>>(
      first, last, value, format, detail::real_precision(format, precision));
}

namespace detail {
/// Turns what was read into the answer of from_chars().
template <class T>
constexpr from_chars_result take_number(const number_read<wide_enough<T>> &all,
                                        const char *first, bool negative,
                                        T &value) noexcept {
  if (all.end == first + (negative ? 1 : 0)) {
    return {first, errc::invalid_argument};
  }
  if (all.overflow ||
      all.value > detail::largest_value<T> + (negative ? 1 : 0)) {
    return {all.end, errc::result_out_of_range};
  }
  value = static_cast<T>(negative ? 0 - all.value : all.value);
  return {all.end, no_error};
}

/// from_chars() for any length and any base.
template <class T>
constexpr from_chars_result read_whole(const char *first, const char *last,
                                       T &value, int base) noexcept {
  using wide = wide_enough<T>;
  const bool negative = has_sign<T> && first != last && *first == '-';
  const char *const digits = first + (negative ? 1 : 0);
  return detail::take_number(
      base == 10 ? detail::read_digits<wide>(digits, last)
                 : detail::read_in_base<wide>(digits, last,
                                              static_cast<unsigned>(base)),
      first, negative, value);
}
} // namespace detail

/// Reads a whole number from the beginning of a text, without spaces in front.
/// Only a type with a sign takes a '-', and none takes a '+'. If there is an
/// error, the value stays as it was.
template <class T, enable_if_t<detail::is_plain_integer<T>, int> = 0>
constexpr from_chars_result from_chars(const char *first, const char *last,
                                       T &value, int base = 10) {
  HEADSTART_EXPECT(base >= 2 && base <= 36, "the base isn't from 2 to 36");
  // Most texts are short, and 12 digits fit in any base. For them a loop
  // without anything else is best.
  if (last - first > (base == 10 ? 15 : 12)) {
    return detail::read_whole(first, last, value, base);
  }
  const bool negative = detail::has_sign<T> && first != last && *first == '-';
  const char *const digits = first + (negative ? 1 : 0);
  const detail::number_read<detail::uint64> few =
      base == 10
          ? detail::read_few_digits(digits, last)
          : detail::read_few_in_base(digits, last, static_cast<unsigned>(base));
  return detail::take_number({few.end, few.value, false}, first, negative,
                             value);
}

/// Reads a floating-point number from the beginning of a text, without spaces
/// or a '+' in front. It is the number of its type that is nearest to the text,
/// and the even one in the middle. A number that is too large or too small for
/// its type is an error, and then the value stays as it was.
template <class T, enable_if_t<detail::is_one_of<T, float, double>, int> = 0>
constexpr from_chars_result
from_chars(const char *first, const char *last, T &value,
           chars_format format = chars_format::general) {
  const bool negative = first != last && *first == '-';
  const char *const digits = first + (negative ? 1 : 0);
  if (!__builtin_is_constant_evaluated() && static_cast<int>(format) != 4) {
    const char *const end =
        detail::read_quickly(digits, last, negative, value, format);
    if (end != nullptr) {
      return {end, detail::no_error};
    }
  }
  errc error = detail::no_error;
  const char *const end =
      detail::read_carefully(digits, last, negative, value, format, error);
  if (end == nullptr) {
    return {first, errc::invalid_argument};
  }
  return {end, error};
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

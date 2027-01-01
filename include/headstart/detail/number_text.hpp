#ifndef HEADSTART_DETAIL_NUMBER_TEXT_HPP
#define HEADSTART_DETAIL_NUMBER_TEXT_HPP

#include "raise.hpp"
#include "read_float.hpp"
#include "stdexcept.hpp"
#include "write_float.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What to_string(), stoi() and the functions like them are made of.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// A whole number as text.
template <class String, class T>
HEADSTART_CONSTEXPR20 String whole_to_text(T value) {
  using number =
      conditional_t<(sizeof(T) > 4),
                    typename sized_integer<sizeof(T)>::without_sign, unsigned>;
  bool negative = false;
  if constexpr (has_sign<T>) {
    negative = value < 0;
  }
  const number size =
      negative ? 0 - static_cast<number>(value) : static_cast<number>(value);
  const auto write = [negative, size](char *to, size_t) {
    *to = '-'; // Without a minus, the first digit replaces this.
    return static_cast<size_t>(
        detail::write_number(to + (negative ? 1 : 0), size) - to);
  };
  if constexpr (is_same_v<typename String::value_type, char>) {
    String text;
    // Up to 15 characters are in the string itself.
    const bool is_short = sizeof(T) <= 4 || size < 100000000000000;
    text.resize_and_overwrite(is_short ? 15 : 40, write);
    return text;
  } else {
    char digits[40]{};
    return String(digits, digits + write(digits, 40));
  }
}

/// A floating-point number as text. From C++26 on it has as many digits as it
/// needs. Before, it is what printf() writes for "%f".
template <class String, class T>
HEADSTART_CONSTEXPR20 String float_to_text(T value) {
  static_assert(sizeof(T) <= 8, "to_string() can't write a long double yet");
  char text[320]{}; // -1.8e308 has 317
#if HEADSTART_STANDARD > 202302L
  const char *const end =
      detail::write_float(text, text + 320, value, no_format, -1);
#else
  const char *const end = detail::write_float(
      text, text + 320, static_cast<double>(value), chars_format::fixed, 6);
#endif
  return String(static_cast<const char *>(text), end);
}

/// Where the digits of a number begin, behind spaces and a sign.
template <class Char> struct number_start {
  const Char *digits;
  bool negative;
};
template <class Char>
constexpr number_start<Char> find_number(const Char *at,
                                         const Char *end) noexcept {
  while (at != end && (*at == ' ' || (*at >= '\t' && *at <= '\r'))) {
    ++at;
  }
  const bool negative = at != end && *at == '-';
  const bool positive = at != end && *at == '+';
  return {at + (negative || positive ? 1 : 0), negative};
}

/// The base that a letter behind a zero stands for, or 0.
template <class Char> constexpr unsigned named_base(Char letter) noexcept {
  if (letter == 'x' || letter == 'X') {
    return 16;
  }
  return letter == 'b' || letter == 'B' ? 2 : 0;
}
/// Where the digits of a whole number begin, behind its 0x or 0b, and what
/// their base is. The base 0 leaves that to the text.
template <class Char> struct whole_start {
  const Char *digits;
  unsigned base;
};
template <class Char>
constexpr whole_start<Char> find_base(const Char *at, const Char *end,
                                      int base) noexcept {
  const bool zero = at != end && *at == '0';
  if (zero && end - at > 2) {
    // In "0xyz" only the zero is a number.
    const unsigned named = detail::named_base(at[1]);
    if (detail::digit_value(at[2]) < named &&
        (base == 0 || static_cast<unsigned>(base) == named)) {
      return {at + 2, named};
    }
  }
  if (base == 0) {
    return {at, zero ? 8U : 10U};
  }
  return {at, static_cast<unsigned>(base)};
}

/// The digits of a whole number: its value and the place behind it.
template <class Char> struct whole_text {
  const Char *end;
  uint64 value;
  bool overflow;
};
template <class Char>
constexpr whole_text<Char> read_any_digits(const Char *at, const Char *end,
                                           unsigned base) noexcept {
  if constexpr (is_same_v<Char, char>) {
    if (base == 10) {
      const number_read<uint64> all = detail::read_digits<uint64>(at, end);
      return {all.end, all.value, all.overflow};
    }
  }
  whole_text<Char> all{at, 0, false};
  for (; all.end != end && detail::digit_value(*all.end) < base; ++all.end) {
    all.overflow |=
        detail::append_digits(all.value, base, detail::digit_value(*all.end));
  }
  return all;
}

/// The end of a number in a text, as its number of characters. Throws if there
/// was no number, or if it was too large or too small.
template <class Char>
constexpr void end_number(const Char *first, const Char *last, size_t *count,
                          bool in_range) {
  if (last == nullptr) {
    detail::raise<invalid_argument>("a text that doesn't begin with a number");
  }
  if (!in_range) {
    detail::raise<out_of_range>("a number in a text is too large for its type");
  }
  if (count != nullptr) {
    *count = static_cast<size_t>(last - first);
  }
}

/// Reads a whole number of type T at the beginning of a text. One without a
/// sign may still have a minus: then it counts backwards from 2^64, as with
/// strtoul().
template <class T, class Char>
constexpr T read_whole_text(const Char *first, const Char *last, size_t *count,
                            int base) {
  HEADSTART_EXPECT(base == 0 || (base >= 2 && base <= 36),
                   "the base is neither 0 nor from 2 to 36");
  constexpr uint64 largest =
      static_cast<uint64>(-1) >> (64 - (8 * sizeof(T)) + (has_sign<T> ? 1 : 0));
  const number_start<Char> start = detail::find_number(first, last);
  const whole_start<Char> begin = detail::find_base(start.digits, last, base);
  const whole_text<Char> all =
      detail::read_any_digits(begin.digits, last, begin.base);
  detail::end_number(first, all.end == begin.digits ? nullptr : all.end, count,
                     !all.overflow &&
                         all.value <=
                             largest + (has_sign<T> && start.negative ? 1 : 0));
  return static_cast<T>(start.negative ? 0 - all.value : all.value);
}

/// Reads a floating-point number at the beginning of a text.
template <class T, class Char>
constexpr T read_float_text(const Char *first, const Char *last,
                            size_t *count) {
  const auto [at, negative] = detail::find_number(first, last);
  const Char *end = nullptr;
  T value = 0;
  errc error = no_error;
  // No word has 0x in front: in "0xinf" only the zero is a number.
  if (last - at > 2 && *at == '0' && (at[1] == 'x' || at[1] == 'X') &&
      (detail::digit_value(at[2]) < 16 || at[2] == '.')) {
    end = detail::read_float(at + 2, last, negative, value, chars_format::hex,
                             error);
  }
  if (end == nullptr) {
    end = detail::read_float(at, last, negative, value, chars_format::general,
                             error);
  }
  detail::end_number(first, end, count, error == no_error);
  return value;
}

/// Lets in all numbers, and what turns into one, such as an enum.
template <class T>
using if_number = enable_if_t<is_integer<decltype(+declval<T>())> ||
                                  is_float<decltype(+declval<T>())>,
                              int>;
template <class String, class T>
HEADSTART_CONSTEXPR20 String number_to_text(T value) {
  if constexpr (is_float<T>) {
    return detail::float_to_text<String>(value);
  } else {
    return detail::whole_to_text<String>(value);
  }
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

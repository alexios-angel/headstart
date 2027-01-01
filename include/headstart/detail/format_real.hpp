#ifndef HEADSTART_DETAIL_FORMAT_REAL_HPP
#define HEADSTART_DETAIL_FORMAT_REAL_HPP

#include "format_write.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// How format() writes floating-point numbers. Only a program that has one
/// makes functions from this.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// No double has more digits behind its point, or in all: all others are zeros.
inline constexpr int most_precision = 1074;

/// What a field asks for, in the words of to_chars().
struct real_form {
  chars_format format = no_format;
  int precision = -1;
  /// How many more digits are asked for than there can be.
  size_t zeros = 0;

  constexpr real_form(char type, int wanted) noexcept : precision(wanted) {
    switch (type) {
    case 'a':
    case 'A':
      format = chars_format::hex;
      break;
    case 'e':
    case 'E':
      format = chars_format::scientific;
      break;
    case 'f':
    case 'F':
      format = chars_format::fixed;
      break;
    default:
      format = type == 0 && wanted < 0 ? no_format : chars_format::general;
    }
    if (wanted < 0 && format != no_format && format != chars_format::hex) {
      precision = 6;
    }
    if (precision > most_precision) {
      zeros = static_cast<size_t>(precision - most_precision);
      precision = most_precision;
    }
  }
};
/// Finds the fewest digits that stand for a number of some type, and puts the
/// parts that it has there in the place of those that it has as a double.
template <class T>
constexpr short_decimal find_digits_of(double value,
                                       float_parts<double> &parts) noexcept {
  const float_parts<T> own = detail::take_apart(static_cast<T>(value));
  parts = {own.mantissa, own.exponent};
  return detail::find_shortest(own);
}

/// A number that a field asks for. A double has every float exactly, so all of
/// them are written as one, and only this knows what is different.
struct real_value {
  double number;
  short_decimal (*find)(double value, float_parts<double> &parts);
  /// The exponent of the smallest numbers of its type, with the bits of a
  /// double behind them.
  int lowest;

  template <class T> static constexpr real_value of(double value) noexcept {
    return {
        value,
        &detail::find_digits_of<T>,
        lowest_exponent<T> + mantissa_bits<T> - mantissa_bits<double>,
    };
  }

  /// write_float() asks these two.
  constexpr void begin_hex(float_parts<double> &parts) const noexcept {
    // The smallest floats have zeros in front.
    if (parts.exponent < lowest) {
      parts.mantissa >>= static_cast<unsigned>(lowest - parts.exponent);
      parts.exponent = lowest;
    }
  }
  constexpr short_decimal
  find_digits(float_parts<double> &parts) const noexcept {
    return find(number, parts);
  }

  /// Writes the digits, or returns nullptr if they don't fit.
  constexpr char *write(char *first, char *last,
                        const real_form &form) const noexcept {
    return detail::write_float(first, last, number, form.format, form.precision,
                               *this);
  }
};

/// How many digits a number has without the zeros in front. 0 has one.
constexpr size_t count_real_digits(const char *text, size_t size) noexcept {
  size_t count = 0;
  for (size_t i = 0; i < size; ++i) {
    count += text[i] != '.' && (count != 0 || text[i] != '0') ? 1 : 0;
  }
  return count == 0 ? 1 : count;
}
/// Where a letter is in a text, or the size of the text.
constexpr size_t find_letter(const char *text, size_t size,
                             char letter) noexcept {
  size_t i = 0;
  while (i < size && text[i] != letter) {
    ++i;
  }
  return i;
}

/// The digits of a finite number, and its exponent, if something comes between
/// them: the point that "{:#}" always has, and zeros.
struct parted_real {
  char power[8]{};
  number_pieces number;

  /// Takes the digits from a place with room for one character more.
  constexpr void part(char *digits, size_t size, char type, bool alternate,
                      const real_form &form) noexcept {
    const bool is_hex = form.format == chars_format::hex;
    number.count = detail::find_letter(digits, size, is_hex ? 'p' : 'e');
    number.tail_size = size - number.count;
    char_traits<char>::copy(power, digits + number.count, number.tail_size);
    if (alternate &&
        detail::find_letter(digits, number.count, '.') == number.count) {
      digits[number.count++] = '.';
    }
    if (type != 'g' && type != 'G') {
      // Without a letter the general form has no zeros at its end.
      number.zeros = form.format == chars_format::general ? 0 : form.zeros;
    } else if (alternate) {
      const size_t all = form.zeros + static_cast<size_t>(form.precision);
      const size_t count = detail::count_real_digits(digits, number.count);
      number.zeros = all > count ? all - count : 0;
    }
  }
};
/// Writes a number into a field, if its digits fit into the room from `text` to
/// `last` with one character more.
template <class Char>
constexpr bool put_real_through(text_sink<Char> &to, const real_value &value,
                                const format_spec<Char> &spec, char *text,
                                char *last) {
  const real_form form(spec.type, spec.precision);
  const char *const end = value.write(text, last, form);
  if (end == nullptr) {
    return false;
  }
  const bool upper = spec.type != 0 && spec.type < 'a';
  if constexpr (is_same_v<Char, char>) {
    // Most fields ask for no more than the digits.
    if (spec.width == 0 && !spec.alternate && !upper && form.zeros == 0 &&
        (spec.sign == 0 || spec.sign == '-')) {
      to.append(text, static_cast<size_t>(end - text));
      return true;
    }
  }
  const bool negative = *text == '-';
  char *const digits = text + (negative ? 1 : 0);
  const bool finite = *digits <= '9';
  parted_real all;
  all.number.add_sign(negative, spec.sign);
  all.number.digits = digits;
  all.number.tail = all.power;
  all.number.count = static_cast<size_t>(end - digits);
  if (finite && (spec.alternate || form.zeros != 0)) {
    all.part(digits, all.number.count, spec.type, spec.alternate, form);
  }
  if (upper) {
    detail::make_upper(digits, digits + all.number.count);
    detail::make_upper(all.power, all.power + all.number.tail_size);
  }
  detail::put_pieces(to, all.number, spec, spec.zeros && finite);
  return true;
}
/// Writes a number that has more digits than most.
template <class Char>
HEADSTART_COLD constexpr void put_long_real(text_sink<Char> &to,
                                            const real_value &value,
                                            const format_spec<Char> &spec) {
  // A minus, 309 digits, a point, those behind it, and one more point.
  constexpr size_t room = 1 + 309 + 1 + most_precision + 1;
  char text[room] HEADSTART_NO_VALUES;
  detail::put_real_through(to, value, spec, text, text + room - 1);
}
template <class Char>
constexpr void put_real(text_sink<Char> &to, const real_value &value,
                        const format_spec<Char> &spec) {
  constexpr size_t room = 64; // is enough for most numbers.
  char text[room] HEADSTART_NO_VALUES;
  if (!detail::put_real_through(to, value, spec, text, text + room - 1)) {
    detail::put_long_real(to, value, spec);
  }
}

template <class Context, class T>
constexpr void
write_real(text_sink<typename Context::char_type> &to, const boxed<Context> &me,
           const format_spec<typename Context::char_type> &spec) {
  if constexpr (is_same_v<T, long double>) {
    const auto number = static_cast<double>(*me.long_real.number);
    detail::put_real(to, real_value::of<double>(number), spec);
  } else {
    detail::put_real(to, real_value::of<T>(me.real.number), spec);
  }
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

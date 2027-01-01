#ifndef HEADSTART_DETAIL_WRITE_FLOAT_HPP
#define HEADSTART_DETAIL_WRITE_FLOAT_HPP

#include "chars_format.hpp"
#include "exact_digits.hpp"
#include "powers_of_ten.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Floating-point numbers as text. A function that writes gives the place
/// behind its text, or a null pointer if there isn't enough room. All of them
/// are templates of the characters or of the number: then a compiler has the
/// least to do for a program that only includes this.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// (10 * tens + rest) * 10^exponent. The rest is one digit, or all of them.
struct short_decimal {
  uint64 tens;
  uint64 rest;
  int exponent;
};

/// The digit that follows, rounded, if `behind` / 2^64 is behind the point.
constexpr uint64 round_digit(uint64 behind, uint64 reach,
                             bool closer) noexcept {
  const wide_number last = detail::multiply_wide(behind, 10);
  if (closer && last.low / 10 > reach / 2) {
    return last.high + 1; // the one below is too far away
  }
  if (last.low + 10 - (uint64{1} << 63U) <= 10) {
    return last.high + (last.high % 2); // in the middle the even one
  }
  return last.high + (last.low >> 63U);
}

/// find_shortest() for a power of two (`closer`) or for any other number.
template <class T>
HEADSTART_ALWAYS_INLINE constexpr short_decimal
search_shortest(float_parts<T> parts, bool closer) noexcept {
  // From one middle to the other it is 0.1 to 1 of this power of ten. So the
  // result is a multiple of it if one is near enough, and has one digit more
  // otherwise.
  const int exponent =
      detail::shift_down((parts.exponent * 1262611) - (closer ? 524031 : 0),
                         22) +
      1;
  const auto shift = static_cast<unsigned>(
      parts.exponent + detail::log2_of_power(-exponent) + 4);
  // The number / 10^exponent, times 2^67.
  const power_product product =
      detail::multiply_by_power(parts.mantissa << shift, -exponent);
  // What is behind the point, and how far the middles are away, times 2^64. A
  // middle itself is near enough if the mantissa is even.
  const uint64 behind = (product.high << 61U) + (product.low >> 3U);
  const uint64 reach = (detail::power_of_ten(-exponent).high >> (4 - shift)) +
                       1 - (2 * (parts.mantissa % 2));
  // No branch here: for most numbers it would be a coin toss.
  const auto up = static_cast<uint64>(behind + reach < behind);
  const uint64 any =
      up | static_cast<uint64>(behind <= reach >> (closer ? 1U : 0U));
  return {
      (product.high >> 3U) + up,
      detail::round_digit(behind, reach, closer) & (any - 1),
      exponent - 1,
  };
}
template <class T>
HEADSTART_COLD constexpr short_decimal
find_shortest_power(float_parts<T> parts) noexcept {
  return detail::search_shortest(parts, true);
}

/// The shortest decimal number that is nearer to mantissa * 2^exponent than to
/// any other number of its type, and of those the nearest. It can have zeros at
/// its end.
///
/// One product decides this for every float and double. What it leaves out
/// changes `behind` and `reach` by less than 1, and a search through all
/// numbers has shown that none comes so close to a limit without lying on it.
/// The page about numbers in docs/design/ has the figures.
template <class T>
HEADSTART_ALWAYS_INLINE constexpr short_decimal
find_shortest(float_parts<T> parts) noexcept {
  // Below a power of two the numbers lie closer together.
  const bool closer = parts.mantissa == uint64{1}
                                            << unsigned{mantissa_bits<T> - 1} &&
                      parts.exponent > lowest_exponent<T>;
  return closer ? detail::find_shortest_power(parts)
                : detail::search_shortest(parts, false);
}

/// The number times 10^power as a whole number, rounded. False if it is too
/// large, or if that isn't certain.
template <class T>
HEADSTART_ALWAYS_INLINE constexpr bool
scale_number(float_parts<T> parts, int power, uint64 &whole) noexcept {
  if (power > 324) {
    return false;
  }
  const int zeros = detail::leading_zeros(parts.mantissa);
  const int places = zeros - parts.exponent - detail::log2_of_power(power) - 1;
  if (places > 64) {
    whole = 0; // it is less than a half
    return true;
  }
  if (places < 1) {
    return false;
  }
  const uint64 mantissa = parts.mantissa << static_cast<unsigned>(zeros);
  uint64 high =
      detail::multiply_wide(mantissa, detail::power_of_ten(power).high).high;
  int up = detail::round_roughly(high, places);
  if (up < 0) {
    const power_product product = detail::multiply_by_power(mantissa, power);
    high = product.high;
    up = detail::round_product(product, places, 0);
  }
  whole = ((high >> static_cast<unsigned>(places - 1)) >> 1U) +
          static_cast<uint64>(up);
  return up >= 0;
}

/// A number rounded to a precision, if that needs no more than 17 digits and is
/// certain.
template <class T>
HEADSTART_ALWAYS_INLINE constexpr bool
round_shortly(float_parts<T> parts, chars_format format, int precision,
              short_decimal &result) noexcept {
  if (parts.mantissa == 0 || precision > 16) {
    return false;
  }
  if (static_cast<int>(format) == 2) {
    result.exponent = -precision;
    return detail::scale_number(parts, precision, result.rest) &&
           result.rest < powers_of_10[17];
  }
  const int digits = static_cast<int>(format) == 1 ? precision + 1
                     : precision == 0              ? 1
                                                   : precision;
  // The exponent of the first digit, or one less.
  int first = detail::shift_down(
      (parts.exponent + 63 - detail::leading_zeros(parts.mantissa)) * 1262611,
      22);
  for (;; ++first) {
    result.exponent = first - digits + 1;
    if (!detail::scale_number(parts, -result.exponent, result.rest)) {
      return false;
    }
    if (result.rest < powers_of_10[digits]) {
      return true;
    }
  }
}

template <class Char>
constexpr Char *copy_text(Char *to, const char *from, int count) noexcept {
  if (!__builtin_is_constant_evaluated()) {
    detail::copy_bytes(to, from, static_cast<size_t>(count));
    return to + count;
  }
  for (int i = 0; i < count; ++i) {
    to[i] = from[i];
  }
  return to + count;
}
template <class Char>
constexpr Char *write_zeros(Char *to, int count) noexcept {
  if (!__builtin_is_constant_evaluated()) {
    detail::fill_bytes(to, '0', static_cast<size_t>(count));
    return to + count;
  }
  for (int i = 0; i < count; ++i) {
    to[i] = '0';
  }
  return to + count;
}

/// Digits, of which the first is worth 10^exponent, or 2^exponent in base 16.
/// In front of them and behind them there is nothing but zeros.
struct decimal_view {
  const char *digits;
  int count;
  int exponent;
};

/// Writes so many digits, beginning with number `from`.
template <class Char>
constexpr Char *write_range(Char *to, const decimal_view &value, int from,
                            int count) noexcept {
  const int zeros = from >= 0 ? 0 : -from < count ? -from : count;
  const int start = from < 0 ? 0 : from < value.count ? from : value.count;
  const int rest = value.count - start;
  const int real = rest < count - zeros ? rest : count - zeros;
  to = detail::write_zeros(to, zeros);
  to = detail::copy_text(to, value.digits + start, real);
  return detail::write_zeros(to, count - zeros - real);
}

/// Writes "e+05", "e-123" or, for base 16, "p+5".
template <class Char>
constexpr Char *write_exponent(Char *to, char letter, int exponent) noexcept {
  *to++ = letter;
  *to++ = exponent < 0 ? '-' : '+';
  const auto size = static_cast<unsigned>(exponent < 0 ? -exponent : exponent);
  if (letter == 'e' && size < 10) {
    *to++ = '0';
  }
  return detail::write_number(to, size);
}

/// Writes any digits, with so many behind the point, or as many as there are if
/// `decimals` is negative. The letter is that of the exponent, or 0 if there
/// shall be none.
template <class Char>
constexpr Char *write_digits(Char *first, const Char *last,
                             const decimal_view &value, int decimals,
                             char letter) noexcept {
  // The first digit is so many places in front of the point.
  const int place = letter == '\0' ? value.exponent : 0;
  const int whole = place < 0 ? 1 : place + 1;
  if (decimals < 0) {
    decimals = value.count - 1 - place;
  }
  char power[16]{};
  const char *const end =
      letter == '\0' ? power
                     : detail::write_exponent(power, letter, value.exponent);
  const auto length = static_cast<int>(end - power);
  const ptrdiff_t others = ptrdiff_t{whole} + (decimals > 0 ? 1 : 0) + length;
  if (last - first < others || last - first - others < decimals) {
    return nullptr;
  }
  first = detail::write_range(first, value, place + 1 - whole, whole);
  if (decimals > 0) {
    *first++ = '.';
    first = detail::write_range(first, value, place + 1, decimals);
  }
  return detail::copy_text(first, power, length);
}

/// The digits of a number, rounded one by one.
template <int Room> struct decimal {
  char digits[Room]{'0'};
  int count = 1;
  int exponent = 0;

  constexpr decimal() noexcept = default;
  constexpr decimal(uint64 number, int last_exponent) noexcept
      : count(detail::count_digits(number)),
        exponent(last_exponent + count - 1) {
    detail::write_number(digits, number);
  }
  constexpr decimal_view view() const noexcept {
    return {digits, count, exponent};
  }

  /// Adds 19 digits.
  constexpr void add_group(uint64 group) noexcept {
    char *at = digits + count;
    *at = static_cast<char>('0' + (group / powers_of_10[18]));
    group %= powers_of_10[18];
    at = detail::write_all_pairs<3>(at + 1, group / powers_of_10[10]);
    detail::write_all_pairs<4>(at, group % powers_of_10[10]);
    count += chunk_digits;
  }

  /// Whether the digits from `wanted` on are more than half of the last one
  /// that stays, or half of it if it is odd. `more` says that they go on.
  constexpr bool is_rounded_up(int wanted, bool more) const noexcept {
    if (wanted < 0 || wanted >= count || digits[wanted] < '5') {
      return false;
    }
    if (more || digits[wanted] > '5') {
      return true;
    }
    for (int i = wanted + 1; i < count; ++i) {
      if (digits[i] != '0') {
        return true;
      }
    }
    return wanted > 0 && digits[wanted - 1] % 2 != 0;
  }
  /// Leaves the first digits only, rounded, and none of the zeros at the end.
  constexpr void round(int wanted, bool more) noexcept {
    const bool up = is_rounded_up(wanted, more);
    const char useless = up ? '9' : '0';
    if (wanted < count) {
      count = wanted < 0 ? 0 : wanted;
    }
    while (count > 0 && digits[count - 1] == useless) {
      --count;
    }
    if (count <= 0) {
      digits[0] = '0';
      count = 1;
      exponent = up ? exponent + 1 : 0;
    }
    if (up) {
      ++digits[count - 1];
    }
  }
};

/// How many digits a T can have, and the groups that the first and the last of
/// them are in.
template <class T>
inline constexpr int most_digits =
    (-lowest_exponent<T> * 7 / 10) + (mantissa_bits<T> / 3) + 2 +
    (2 * chunk_digits);

/// The exact digits of a number that isn't 0, rounded: `wanted` of them, or if
/// `fixed` is true, that many behind the point.
template <class T>
constexpr decimal<most_digits<T>>
exact_decimal(float_parts<T> parts, int wanted, bool fixed) noexcept {
  exact_digits<T> rest(parts.mantissa, parts.exponent);
  uint64 first = 0;
  while (first == 0) {
    first = rest.next();
  }
  decimal<most_digits<T>> all(first, rest.exponent() + chunk_digits);
  if (fixed) {
    wanted += all.exponent + 1;
  }
  while (all.count <= wanted && !rest.is_done()) {
    all.add_group(rest.next());
  }
  all.round(wanted, !rest.is_done());
  return all;
}

/// Whether a number has an exponent, by its format, how many digits it has, and
/// what the first of them is worth. A format of 0 stands for the shorter text,
/// or the one without an exponent if both are equally long.
constexpr bool has_exponent(chars_format format, int precision, int count,
                            int exponent) noexcept {
  switch (static_cast<int>(format)) {
  case 1:
    return true;
  case 2:
    return false;
  case 0: {
    const int zeros = exponent - count + 1;
    return count == 1 ? zeros < -3 || zeros > 4
                      : zeros < -count - 3 || zeros > 5;
  }
  default:
    return exponent < -4 || exponent >= (precision < 0    ? 6
                                         : precision == 0 ? 1
                                                          : precision);
  }
}

/// Writes a number with more digits than a word has, or one that a quick way
/// can't round.
template <class T, class Char>
constexpr Char *write_long(Char *first, const Char *last, float_parts<T> parts,
                           chars_format format, int precision) noexcept {
  decimal<most_digits<T>> all;
  const bool is_fixed = static_cast<int>(format) == 2;
  if (parts.mantissa != 0) {
    // Behind these there are only zeros.
    constexpr int most = most_digits<T> - lowest_exponent<T>;
    const int wanted = precision < most ? precision : most;
    const bool one_more = static_cast<int>(format) == 1 || wanted == 0;
    all = detail::exact_decimal(parts, wanted + (!is_fixed && one_more ? 1 : 0),
                                is_fixed);
  }
  const bool is_scientific =
      detail::has_exponent(format, precision, all.count, all.exponent);
  return detail::write_digits(first, last, all.view(),
                              static_cast<int>(format) == 3 ? -1 : precision,
                              is_scientific ? 'e' : '\0');
}

/// Writes a number in base 16. With a precision a number below the usual ones
/// begins with 0, as printf() has it.
template <class T, class Char>
constexpr Char *write_hex_float(Char *first, const Char *last,
                                float_parts<T> parts, int precision) noexcept {
  constexpr int digits = (mantissa_bits<T> + 2) / 4; // behind the point
  uint64 value = parts.mantissa
                 << unsigned{(4 * digits) - mantissa_bits<T> + 1};
  int exponent = value == 0 ? 0 : parts.exponent + mantissa_bits<T> - 1;
  if (precision < 0) {
    precision = 0;
    if (value != 0) {
      const int shift = (4 * digits) - 63 + detail::leading_zeros(value);
      value <<= static_cast<unsigned>(shift);
      exponent -= shift;
      precision = digits - (detail::trailing_zeros(value) / 4);
    }
  } else if (precision < digits) {
    // To the nearest, and to an even last digit in the middle.
    const auto lost = static_cast<unsigned>(4 * (digits - precision));
    const uint64 odd = (value >> lost) % 2;
    value = (value + (uint64{1} << (lost - 1)) - 1 + odd) >> lost << lost;
  }
  char text[digits + 1]{};
  for (int i = digits; i >= 0; --i) {
    text[i] = hex_pairs[(2 * (value % 16)) + 1];
    value /= 16;
  }
  return detail::write_digits(first, last, {text, digits + 1, exponent},
                              precision, 'p');
}

/// Up to 24 characters in three words, the first one in the lowest byte of the
/// first word. A number of up to 17 digits is made here, and then written at
/// once.
template <class Char> struct short_text {
  uint64 first;
  uint64 next;
  uint64 last;

  /// Puts a point in front of a character of a word.
  static constexpr uint64 insert_point(uint64 word, int place) noexcept {
    const auto bits = static_cast<unsigned>(8 * place);
    const uint64 behind = word >> bits;
    return (word - (behind << bits)) |
           (((behind << 8U) | unsigned{'.'}) << bits);
  }
  /// Puts a point behind the first 1 to 16 characters.
  HEADSTART_ALWAYS_INLINE constexpr short_text
  with_point(int place) const noexcept {
    const uint64 second = (next << 8U) | (first >> 56U);
    const uint64 third = (last << 8U) | (next >> 56U);
    if (place < 8) {
      return {insert_point(first, place), second, third};
    }
    if (place < 16) {
      return {first, insert_point(next, place - 8), third};
    }
    return {first, next, insert_point(last, 0)};
  }
  /// Puts "0." and more zeros in front, 2 to 7 characters.
  HEADSTART_ALWAYS_INLINE constexpr short_text
  with_zeros(int count) const noexcept {
    const auto bits = static_cast<unsigned>(8 * count);
    constexpr uint64 zeros = 0x3030303030302e30;
    return {
        (zeros << (64 - bits) >> (64 - bits)) | (first << bits),
        (next << bits) | (first >> (64 - bits)),
        (last << bits) | (next >> (64 - bits)),
    };
  }

  /// Writes the first characters, 1 to 23. At run time the last word reaches
  /// back over characters that are there already.
  HEADSTART_ALWAYS_INLINE constexpr void write(Char *to,
                                               int count) const noexcept {
    if (__builtin_is_constant_evaluated() || count < 4) {
      for (int i = 0; i < count; ++i) {
        const uint64 word = i < 8 ? first : i < 16 ? next : last;
        to[i] = static_cast<Char>(word >> static_cast<unsigned>(i % 8 * 8));
      }
      return;
    }
    if (count < 8) {
      detail::store_word<4>(to, first);
      detail::store_word<4>(to + count - 4,
                            first >> static_cast<unsigned>((8 * count) - 32));
      return;
    }
    const bool large = count >= 16;
    const uint64 before = large ? next : first;
    const uint64 behind = large ? last : next;
    const auto bits = static_cast<unsigned>(count % 8 * 8);
    detail::store_word(to, first);
    detail::store_word(to + (large ? 8 : 0), before);
    detail::store_word(to + count - 8,
                       (before >> bits) | (behind << 1U << (63 - bits)));
  }
};

/// A number of up to 17 digits as text.
template <class Char> struct decimal_text {
  short_text<Char> digits; // with zeros behind them
  int all;                 // how many there are
  int count;               // the same without the zeros at the end
  int exponent;            // the first one is worth 10^this
};

template <class Char>
HEADSTART_ALWAYS_INLINE constexpr decimal_text<Char>
spread_decimal(short_decimal value) noexcept {
  int all = 17;
  if (value.tens < powers_of_10[15]) {
    const uint64 number = (10 * value.tens) + value.rest;
    all = detail::count_digits(number);
    value.tens = number * powers_of_10[17 - all] / 10;
    value.rest = number * powers_of_10[17 - all] % 10;
  }
  const uint64 first = detail::spread_digits(value.tens / powers_of_10[8]);
  const uint64 next = detail::spread_digits(value.tens % powers_of_10[8]);
  const uint64 end = next != 0 ? next : first | 1U;
  const int few = (next != 0 ? 16 : 8) - (detail::leading_zeros(end) / 8);
  return {
      {first | zero_digits, next | zero_digits, value.rest | zero_digits},
      all,
      value.rest != 0 ? 17 : few,
      value.exponent + all - 1,
  };
}

/// Writes the first digits of a number with an exponent.
template <class Char>
HEADSTART_ALWAYS_INLINE constexpr Char *
write_short_scientific(Char *first, const Char *last,
                       const decimal_text<Char> &value, int count) noexcept {
  const auto size = static_cast<unsigned>(value.exponent < 0 ? -value.exponent
                                                             : value.exponent);
  const int length = count > 1 ? count + 1 : 1;
  if (last - first < length + (size < 100 ? 4 : 5)) {
    return nullptr;
  }
  (count > 1 ? value.digits.with_point(1) : value.digits).write(first, length);
  first += length;
  *first = 'e';
  first[1] = value.exponent < 0 ? '-' : '+';
  // The last two digits replace the first one if there are only two.
  first[2] = static_cast<Char>('0' + (size / 100));
  first += size < 100 ? 4 : 5;
  detail::copy_pair(first - 2, digit_pairs + (size_t{2} * (size % 100)));
  return first;
}

/// The same without an exponent, if the first digit is worth 10^-5 to 10^16.
template <class Char>
HEADSTART_ALWAYS_INLINE constexpr Char *
write_short_fixed(Char *first, const Char *last,
                  const decimal_text<Char> &value, int count) noexcept {
  const int whole = value.exponent + 1;
  short_text<Char> text = value.digits;
  int length = whole;
  if (whole <= 0) {
    text = text.with_zeros(2 - whole);
    length = count + 2 - whole;
  } else if (whole < count) {
    text = text.with_point(whole);
    length = count + 1;
  }
  if (last - first < length) {
    return nullptr;
  }
  text.write(first, length);
  return first + length;
}

/// Writes a number of up to 17 digits in the form that a format asks for.
template <class T, class Char>
HEADSTART_ALWAYS_INLINE constexpr Char *
write_short(Char *first, const Char *last, float_parts<T> parts,
            short_decimal value, chars_format format, int precision) noexcept {
  const auto text = detail::spread_decimal<Char>(value);
  const bool all = precision >= 0 && static_cast<int>(format) != 3;
  const int count = all ? text.all : text.count;
  if (detail::has_exponent(format, precision, count, text.exponent)) {
    return detail::write_short_scientific(first, last, text, count);
  }
  if (parts.exponent > 0 && precision < 0 && text.exponent >= count) {
    // Zeros would stand for digits that the shortest text leaves out, and that
    // would be another number.
    return detail::write_long(first, last, parts, chars_format::fixed, 0);
  }
  if (text.exponent >= -5) {
    return detail::write_short_fixed(first, last, text, count);
  }
  Char digits[24]{};
  text.digits.write(digits, 17);
  return detail::write_digits(first, last, {digits, count, text.exponent}, -1,
                              '\0');
}

/// What depends on the type of a number: where the smallest ones begin in base
/// 16, and which are the fewest digits that stand for it. Who hands over a
/// float as a double says both for the float, and changes the parts to its own.
struct same_type {
  template <class T>
  HEADSTART_ALWAYS_INLINE constexpr void
  begin_hex(float_parts<T> & /*parts*/) const noexcept {}
  template <class T>
  HEADSTART_ALWAYS_INLINE constexpr short_decimal
  find_digits(float_parts<T> &parts) const noexcept {
    return detail::find_shortest(parts);
  }
};

/// Writes a floating-point number. The format can be `no_format`, and a
/// negative precision stands for none.
template <class T, class Char, class Type = same_type>
HEADSTART_ALWAYS_INLINE constexpr Char *
write_float(Char *first, const Char *last, T value, chars_format format,
            int precision, Type of_type = Type()) noexcept {
  if (first == last) {
    return nullptr;
  }
  // Without a minus, the first digit replaces this.
  *first = '-';
  first += static_cast<ptrdiff_t>(detail::is_negative(value));
  float_parts<T> parts = detail::take_apart(value);
  if (parts.exponent == infinite_exponent<T>) {
    return last - first < 3
               ? nullptr
               : detail::copy_text(first, parts.mantissa == 0 ? "inf" : "nan",
                                   3);
  }
  if (static_cast<int>(format) == 4) {
    of_type.begin_hex(parts);
    return detail::write_hex_float(first, last, parts, precision);
  }
  short_decimal digits{0, 0, 0};
  if (precision >= 0) {
    if (!detail::round_shortly(parts, format, precision, digits)) {
      return detail::write_long(first, last, parts, format, precision);
    }
  } else if (parts.mantissa != 0) {
    digits = of_type.find_digits(parts);
  }
  return detail::write_short(first, last, parts, digits, format, precision);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

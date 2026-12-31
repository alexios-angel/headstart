#ifndef HEADSTART_DETAIL_READ_FLOAT_HPP
#define HEADSTART_DETAIL_READ_FLOAT_HPP

#include "errc.hpp"
#include "write_float.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Text as floating-point numbers. Nothing here calculates with floating point,
/// so the rounding mode doesn't matter. At run time a quick way comes first. It
/// takes up to 19 digits, and leaves everything that it isn't sure about to the
/// careful one.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The digits of a number in a text: digits * 10^exponent, or in base 16
/// digits * 2^exponent.
template <class Char> struct float_text {
  const Char *end;    // behind them, or null if there are none
  const Char *start;  // behind the zeros at the beginning
  uint64 digits;      // the first 19 of the others, or 16 in base 16
  long long exponent; // of the last of those
  bool more;          // whether others than 0 follow

  /// Adds the digit at a place.
  constexpr void add(const Char *at, unsigned digit, bool is_hex,
                     bool behind_point) noexcept {
    const int step = is_hex ? 4 : 1; // what the place of a digit adds
    if (digits >= (is_hex ? uint64{1} << 60U : powers_of_10[18])) {
      more = more || digit != 0;
      exponent += behind_point ? 0 : step;
      return;
    }
    digits = (digits * (is_hex ? 16 : 10)) + digit;
    exponent -= behind_point ? step : 0;
    start = digits == 0 ? at + 1 : start;
  }
};

/// Reads digits as far as they go, with a point somewhere among them.
template <class Char>
constexpr float_text<Char> read_mantissa(const Char *at, const Char *last,
                                         bool is_hex) noexcept {
  float_text<Char> text{nullptr, at, 0, 0, false};
  bool point = false;
  bool any = false;
  for (; at != last; ++at) {
    const unsigned digit = detail::digit_value(*at);
    if (digit < (is_hex ? 16U : 10U)) {
      text.add(at, digit, is_hex, point);
      any = true;
    } else if (*at == '.' && !point) {
      point = true;
    } else {
      break;
    }
  }
  text.end = any ? at : nullptr;
  return text;
}

/// Reads an exponent with its letter, a small one, in front. If it is none, the
/// place stays where it is.
template <class Char>
constexpr const Char *read_exponent(const Char *at, const Char *last,
                                    char letter, long long &value) noexcept {
  if (last - at < 2 || (static_cast<unsigned char>(*at) | 32U) !=
                           static_cast<unsigned char>(letter)) {
    return at;
  }
  const Char *digits = at + 1;
  const bool negative = *digits == '-';
  if (negative || *digits == '+') {
    ++digits;
  }
  // No text is long enough to make up for an exponent like the largest one.
  constexpr long long enough = 100000000000000000;
  long long size = 0;
  const Char *end = digits;
  for (; end != last && *end >= '0' && *end <= '9'; ++end) {
    size = size < enough ? (size * 10) + (*end - '0') : size;
  }
  if (end == digits) {
    return at;
  }
  value += negative ? -size : size;
  return end;
}

/// How all digits of a text compare with those of another number: below 0 if
/// they are less, above 0 if they are more.
template <class T, class Char>
constexpr int compare_digits(const float_text<Char> &text,
                             float_parts<T> other) noexcept {
  constexpr int all = most_digits<T>;
  const decimal<all> number = detail::exact_decimal(other, all, false);
  const long long first = text.exponent + detail::count_digits(text.digits) - 1;
  if (first != number.exponent) {
    return first < number.exponent ? -1 : 1;
  }
  int i = 0;
  for (const Char *at = text.start; at != text.end; ++at) {
    if (*at == '.') {
      continue;
    }
    const char digit = i < number.count ? number.digits[i] : '0';
    if (*at != digit) {
      return *at < digit ? -1 : 1;
    }
    ++i;
  }
  return i < number.count ? -1 : 0;
}

/// Whether a text is nearer to the number above `parts` than to that one, or in
/// the middle, and then the one above is even.
template <class T, class Char>
constexpr bool is_nearer_above(const float_text<Char> &text,
                               float_parts<T> parts) noexcept {
  const int order = detail::compare_digits<T>(
      text, {(2 * parts.mantissa) + 1, parts.exponent - 1});
  return order > 0 || (order == 0 && parts.mantissa % 2 != 0);
}

/// How many bits have to go from high * 2^exponent, so that a mantissa stays.
/// `high` has its first or its second bit. A small number loses more of them.
template <class T>
constexpr int count_lost_bits(uint64 high, int exponent) noexcept {
  const int usual = 64 - mantissa_bits<T> - (high >> 63U != 0 ? 0 : 1);
  const int at_least = lowest_exponent<T> - exponent;
  return usual < at_least ? at_least : usual;
}

/// Turns the text of a number that isn't 0 into the nearest T: with a product
/// of its first 19 digits and a power of ten (Eisel and Lemire), if that is
/// enough to round it. If it is too large for its type, or would be 0, that is
/// an error.
template <class T, class Char>
constexpr errc convert_text(const float_text<Char> &text, bool is_hex,
                            bool negative, T &value) noexcept {
  // For a type of up to 64 bits everything else is infinite, or 0.
  const auto power = static_cast<int>(text.exponent);
  if (power != text.exponent || power < (is_hex ? -1200 : -342) ||
      power > (is_hex ? 1100 : 308)) {
    return errc::result_out_of_range;
  }
  const int zeros = detail::leading_zeros(text.digits);
  const uint64 first = text.digits << static_cast<unsigned>(zeros);
  const uint64 more = text.more ? 1 : 0;
  const power_product product = is_hex
                                    ? power_product{first, more, 0, power, true}
                                    : detail::multiply_by_power(first, power);
  const int lost =
      detail::count_lost_bits<T>(product.high, product.exponent - zeros);
  if (lost > 64) {
    return errc::result_out_of_range; // less than half of the smallest number
  }
  float_parts<T> parts{
      (product.high >> static_cast<unsigned>(lost - 1)) >> 1U,
      product.exponent - zeros + lost,
  };
  // With 19 digits there are at most 4 zeros. So digits behind them are worth
  // less than 2^4 in the first factor, and less than that in the product.
  int up = detail::round_product(product, lost, text.more && !is_hex ? 17 : 0);
  if (up < 0) {
    up = detail::is_nearer_above(text, parts) ? 1 : 0;
  }
  parts.mantissa += static_cast<uint64>(up);
  const bool carried = parts.mantissa >> unsigned{mantissa_bits<T>} != 0;
  if (parts.mantissa == 0 ||
      parts.exponent + (carried ? 1 : 0) >= infinite_exponent<T>) {
    return errc::result_out_of_range;
  }
  value = detail::put_together(parts, negative);
  return no_error;
}

/// Whether a text begins with a word of small letters, or the same in large
/// ones.
template <class Char>
constexpr bool has_word(const Char *at, const Char *last, const char *word,
                        int length) noexcept {
  if (last - at < length) {
    return false;
  }
  for (int i = 0; i < length; ++i) {
    if ((static_cast<unsigned char>(at[i]) | 32U) !=
        static_cast<unsigned char>(word[i])) {
      return false;
    }
  }
  return true;
}

/// Reads "inf", "infinity", "nan" or "nan(letters_and_digits)", behind its
/// sign. Gives the place behind it, or a null pointer if there is none.
template <class T, class Char>
constexpr const Char *read_float_word(const Char *at, const Char *last,
                                      bool negative, T &value) noexcept {
  if (detail::has_word(at, last, "inf", 3)) {
    const auto huge = static_cast<T>(__builtin_huge_val());
    value = negative ? -huge : huge;
    return at + (detail::has_word(at, last, "infinity", 8) ? 8 : 3);
  }
  if (!detail::has_word(at, last, "nan", 3)) {
    return nullptr;
  }
  const auto nan = static_cast<T>(__builtin_nan(""));
  value = negative ? -nan : nan;
  at += 3;
  if (at == last || *at != '(') {
    return at;
  }
  const Char *end = at + 1;
  while (end != last && (*end == '_' || detail::digit_value(*end) < 36)) {
    ++end;
  }
  return end != last && *end == ')' ? end + 1 : at;
}

/// Reads any floating-point number, behind its sign. Gives the place behind it,
/// or a null pointer if there is none. If there is an error, the value stays as
/// it was.
template <class T, class Char>
HEADSTART_COLD constexpr const Char *
read_carefully(const Char *at, const Char *last, bool negative, T &value,
               chars_format format, errc &error) noexcept {
  const bool is_hex = static_cast<int>(format) == 4;
  float_text<Char> text = detail::read_mantissa(at, last, is_hex);
  if (text.end == nullptr) {
    return detail::read_float_word(at, last, negative, value);
  }
  const Char *end = text.end;
  if (static_cast<int>(format) != 2) {
    end = detail::read_exponent(end, last, is_hex ? 'p' : 'e', text.exponent);
    if (end == text.end && static_cast<int>(format) == 1) {
      return nullptr;
    }
  }
  if (text.digits == 0) {
    value = negative ? -T(0) : T(0);
  } else {
    error = detail::convert_text(text, is_hex, negative, value);
  }
  return end;
}

/// The digits at the beginning of a text, as digits * 10^exponent. If this
/// isn't certain, the digits are 0.
template <class Char> struct quick_text {
  const Char *end;
  uint64 digits;
  long long exponent;
};

/// What a point is where digits are 0 to 9.
inline constexpr unsigned point_digit = unsigned{'.'} ^ unsigned { '0' };

/// The last characters of a text as digits, up to seven of them: the last one
/// is the highest byte, and in front of the first there are zeros.
template <class Char>
inline uint64 load_few(const Char *first, const Char *last) noexcept {
  constexpr uint64 zeros = 0x30303030;
  const ptrdiff_t count = last - first;
  if (count >= 4) {
    // Where both halves overlap they are equal.
    const uint64 start = detail::load_half(first) ^ zeros;
    const uint64 end = detail::load_half(last - 4) ^ zeros;
    return (end << 32U) | (start << static_cast<unsigned>(64 - (8 * count)));
  }
  uint64 word = 0;
  for (; first != last; ++first) {
    const uint64 digit = static_cast<unsigned char>(*first) ^ unsigned { '0' };
    word = (word >> 8U) | (digit << 56U);
  }
  return word;
}

/// Reads a text of less than eight characters, if all of them are digits but
/// for one point.
template <class Char>
HEADSTART_ALWAYS_INLINE quick_text<Char>
read_short_text(const Char *first, const Char *last) noexcept {
  uint64 word = detail::load_few(first, last);
  bool good = true;
  const int place = detail::count_digit_bits(word);
  if (place != 64) {
    // The digits in front of the point take its place.
    const auto bits = static_cast<unsigned>(place);
    const uint64 behind = word >> bits;
    word -= behind << bits;
    word = (word << 8U) | (behind >> 8U << 8U << bits);
    good =
        (behind & 255U) == point_digit && detail::count_digit_bits(word) == 64;
  }
  return {
      last,
      good ? detail::join_digits(word) : 0,
      place == 64 ? 0 : (place / 8) - 7,
  };
}

/// Reads a text of eight characters or more, if there aren't too many digits.
template <class Char>
HEADSTART_ALWAYS_INLINE quick_text<Char>
read_usual_text(const Char *first, const Char *last) noexcept {
  uint64 digits = 0;
  const Char *point = nullptr; // the place behind it
  const Char *at = first;
  while (at != last) {
    // The rest comes from the last eight characters.
    const ptrdiff_t rest = last - at;
    uint64 word = 0;
    if (rest >= 8) {
      word = detail::load_word(at) ^ zero_digits;
    } else {
      const auto known = static_cast<unsigned>(64 - (8 * rest));
      word = (detail::load_word(last - 8) >> known) ^ zero_digits;
    }
    const int bits = detail::count_digit_bits(word);
    if (bits == 64) {
      digits = (digits * powers_of_10[8]) + detail::join_digits(word);
      at += 8;
      continue;
    }
    digits = (digits * powers_of_10[bits / 8]) +
             detail::join_some_digits(word, bits);
    at += bits / 8;
    if (point != nullptr ||
        ((word >> static_cast<unsigned>(bits)) & 255U) != point_digit) {
      break;
    }
    ++at;
    point = at;
  }
  const ptrdiff_t count = at - first - (point != nullptr ? 1 : 0);
  return {
      at,
      count > chunk_digits ? 0 : digits,
      point != nullptr ? point - at : 0,
  };
}

/// Turns digits * 10^exponent into the nearest T with one product, if that is
/// enough to be sure and the number is a usual one.
template <class T, class Char>
HEADSTART_ALWAYS_INLINE bool convert_quickly(const quick_text<Char> &text,
                                             bool negative, T &value) noexcept {
  if (text.digits == 0 || text.exponent < -342 || text.exponent > 308) {
    return false;
  }
  const auto power = static_cast<int>(text.exponent);
  const int zeros = detail::leading_zeros(text.digits);
  // The first bit is the highest or the next one. From now on it is the next
  // one. Everything that is left out adds less than 2.
  uint64 high =
      detail::multiply_wide(text.digits << static_cast<unsigned>(zeros),
                            detail::power_of_ten(power).high)
          .high;
  const int carry = static_cast<int>(high >> 63U);
  high >>= static_cast<unsigned>(carry);
  constexpr int lost = 63 - mantissa_bits<T>;
  const int up = detail::round_roughly(high, lost);
  const int exponent = detail::log2_of_power(power) + 1 - zeros + carry + lost;
  // Neither below the usual numbers nor among the largest ones.
  if (up < 0 || static_cast<unsigned>(exponent - lowest_exponent<T>) >
                    unsigned{exponent_count<T> - 4}) {
    return false;
  }
  const uint64 mantissa = (high >> unsigned{lost}) + static_cast<uint64>(up);
  value = detail::put_together(float_parts<T>{mantissa, exponent}, negative);
  return true;
}

/// The quick way of read_carefully(). It gives a null pointer if it isn't sure.
template <class T, class Char>
HEADSTART_ALWAYS_INLINE const Char *
read_quickly(const Char *first, const Char *last, bool negative, T &value,
             chars_format format) noexcept {
  quick_text<Char> text = last - first < 8
                              ? detail::read_short_text(first, last)
                              : detail::read_usual_text(first, last);
  const Char *end = text.end;
  if (end != last && static_cast<unsigned>(format) % 2 != 0) {
    end = detail::read_exponent(end, last, 'e', text.exponent);
  }
  const bool complete = end != text.end || static_cast<int>(format) != 1;
  return complete && detail::convert_quickly(text, negative, value) ? end
                                                                    : nullptr;
}

/// Reads any floating-point number, behind its sign, in the quickest way that
/// is right. The answers are those of read_carefully(), which is the only way
/// for wide characters.
template <class T, class Char>
HEADSTART_ALWAYS_INLINE constexpr const Char *
read_float(const Char *first, const Char *last, bool negative, T &value,
           chars_format format, errc &error) noexcept {
  if constexpr (sizeof(Char) == 1) {
    const Char *end = nullptr;
    // Not in a const variable: its first value would be worked out while
    // compiling, where the answer is always yes.
    if (!__builtin_is_constant_evaluated() && static_cast<int>(format) != 4) {
      end = detail::read_quickly(first, last, negative, value, format);
    }
    if (end != nullptr) {
      return end;
    }
  }
  return detail::read_carefully(first, last, negative, value, format, error);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

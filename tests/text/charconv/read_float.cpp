#include "check.hpp"
#include "hard_numbers.hpp"

#include <headstart/cmath.hpp>

#include <cstdio>
#include <cstring>
#include <limits>
#include <string>

namespace hs = headstart;
namespace detail = headstart::detail;
using hs::chars_format;

// The short names below aren't global ones. Templates of the headers have local
// variables with the same names, and Visual Studio would warn that they hide
// these (C4459).
namespace reading {
namespace {
constexpr auto scientific = chars_format::scientific;
constexpr auto fixed = chars_format::fixed;
constexpr auto general = chars_format::general;
constexpr auto hex = chars_format::hex;

/// A text, how much of it is the number, and the number itself. 7 stands for a
/// value that stays as it was.
template <class T> struct known {
  const char *text;
  chars_format format;
  int length;
  hs::errc error;
  T value;
};
constexpr auto good = hs::errc();
constexpr auto invalid = hs::errc::invalid_argument;
constexpr auto range = hs::errc::result_out_of_range;

template <class T, int Count>
constexpr void read_all(const known<T> (&all)[Count]) {
  for (const known<T> &one : all) {
    const char *end = one.text;
    while (*end != '\0') {
      ++end;
    }
    T value = 7;
    const hs::from_chars_result result =
        hs::from_chars(one.text, end, value, one.format);
    CHECK_EQ(static_cast<int>(result.ptr - one.text), one.length);
    CHECK(result.ec == one.error);
    CHECK_EQ(value, one.value);
    // Zero has a sign, too.
    CHECK_EQ(hs::signbit(value), hs::signbit(one.value));
  }
}

using limits = std::numeric_limits<double>;
constexpr double most = (limits::max)();
constexpr double least = limits::denorm_min();
constexpr double infinity = limits::infinity();

constexpr known<double> forms[] = {
    {"", general, 0, invalid, 7},
    {"-", general, 0, invalid, 7},
    {"+1", general, 0, invalid, 7},
    {" 1", general, 0, invalid, 7},
    {".", general, 0, invalid, 7},
    {"-.", general, 0, invalid, 7},
    {".e1", general, 0, invalid, 7},
    {"5", general, 1, good, 5},
    {".5", general, 2, good, 0.5},
    {"5.", general, 2, good, 5},
    {"5.e1", general, 4, good, 50},
    {"5.e1", fixed, 2, good, 5},
    {"5.e1", scientific, 4, good, 50},
    {"5.1", scientific, 0, invalid, 7},
    {"1..2", general, 2, good, 1},
    {"1e", general, 1, good, 1},
    {"1e", scientific, 0, invalid, 7},
    {"1e+", general, 1, good, 1},
    {"1e-", general, 1, good, 1},
    {"1e+-2", general, 1, good, 1},
    {"1E+05.5", general, 5, good, 100000},
    {"1e5e5", general, 3, good, 100000},
    {"1.5e-3x", general, 6, good, 0.0015},
    {"1,5", general, 1, good, 1},
    {"-0", general, 2, good, -0.0},
    {"0x1p3", general, 1, good, 0},
    {"-0.0e5", general, 6, good, -0.0},
    {"0e99999999999999999999", general, 22, good, 0},
    {"00000000000000000000000001.5", general, 28, good, 1.5},
    {"0.00000000000000000000000000000000000001", general, 40, good, 1e-38},
};
constexpr known<double> words[] = {
    {"inf", general, 3, good, infinity},
    {"-INF", fixed, 4, good, -infinity},
    {"infinit", scientific, 3, good, infinity},
    {"InfinityX", hex, 8, good, infinity},
    {"in", general, 0, invalid, 7},
    {"na", general, 0, invalid, 7},
    {"-i", general, 0, invalid, 7},
};
constexpr known<double> edges[] = {
    {"1e400", general, 5, range, 7},
    {"-1e400", general, 6, range, 7},
    {"1e-400", general, 6, range, 7},
    {"1e99999999999999999999", general, 22, range, 7},
    {"1e-99999999999999999999", general, 23, range, 7},
    {"1e308", general, 5, good, 1e308},
    {"1.7976931348623157e308", general, 22, good, most},
    {"1.7976931348623158e308", general, 22, good, most},
    {"1.7976931348623159e308", general, 22, range, 7},
    {"2.4703282292062327e-324", general, 23, range, 7},
    {"2.4703282292062328e-324", general, 23, good, least},
    {"4.9e-324", general, 8, good, least},
    {"9007199254740993", general, 16, good, 9007199254740992},
    {"9007199254740993.0", general, 18, good, 9007199254740992},
    {"9007199254740995", general, 16, good, 9007199254740996},
    {"9007199254740993.00000000000000000000000000001", general, 46, good,
     9007199254740994},
    {"9007199254740992.99999999999999999999999999999", general, 46, good,
     9007199254740992},
    // The first digits of a middle, which has more, and is above an odd number.
    {"1.00000000000000033306690738754696212708950042724609", general, 52, good,
     0x1.0000000000001p0},
    // 10^23 is a middle, and a little less has one digit less.
    {"1e23", general, 4, good, 9.999999999999999e22},
    {"99999999999999999999999.999", general, 27, good, 9.999999999999999e22},
    {"100000000000000000000000.001", general, 28, good, 1.0000000000000001e23},
};
constexpr known<double> hex_texts[] = {
    {"p1", hex, 0, invalid, 7},
    {".", hex, 0, invalid, 7},
    {"0x1p3", hex, 1, good, 0},
    {"1p3", hex, 3, good, 8},
    {"1.8P-1", hex, 6, good, 0.75},
    {".8p1", hex, 4, good, 1},
    {"A.bp4", hex, 5, good, 171},
    {"1p", hex, 1, good, 1},
    {"1p+", hex, 1, good, 1},
    {"1p+-3", hex, 1, good, 1},
    {"1e5", hex, 3, good, 485},
    {"-0p5", hex, 4, good, -0.0},
    {"1p1024", hex, 6, range, 7},
    {"1.fffffffffffff7p1023", hex, 21, good, most},
    {"1.fffffffffffff8p1023", hex, 21, range, 7},
    {"1p-1074", hex, 7, good, least},
    {"1p-1075", hex, 7, range, 7},
    {"1.00000000000000000001p-1075", hex, 28, good, least},
    {"1.00000000000008", hex, 16, good, 1},
    {"1.000000000000080000001", hex, 23, good, 0x1.0000000000001p0},
    {"1.00000000000018", hex, 16, good, 0x1.0000000000002p0},
    {"00000000000000000000000000001", hex, 29, good, 1},
    {"10000000000000000000000000000p-112", hex, 34, good, 1},
};
constexpr known<float> float_texts[] = {
    {"0.1", general, 3, good, 0.1F},
    {"3.4028235677973366e38", general, 21, good,
     (std::numeric_limits<float>::max)()},
    {"3.4028235677973367e38", general, 21, range, 7},
    {"7.006492321624085e-46", general, 21, range, 7},
    {"7.006492321624086e-46", general, 21, good,
     std::numeric_limits<float>::denorm_min()},
    {"1e300", general, 5, range, 7},
    {"1e-300", general, 6, range, 7},
    {"16777217", general, 8, good, 16777216},
    {"16777217.0000000000000000000001", general, 31, good, 16777218},
    {"1p-150", hex, 6, range, 7},
};
} // namespace

CONSTEXPR_TEST(read_float, forms) { read_all(forms); }
CONSTEXPR_TEST(read_float, words) { read_all(words); }
CONSTEXPR_TEST(read_float, edges) { read_all(edges); }
CONSTEXPR_TEST(read_float, in_base_16) { read_all(hex_texts); }
CONSTEXPR_TEST(read_float, of_type_float) { read_all(float_texts); }

constexpr void reads_nan(const char *text, int size, int length, double sign) {
  double value = 7;
  const hs::from_chars_result result = hs::from_chars(text, text + size, value);
  CHECK(result.ec == good);
  CHECK_EQ(static_cast<int>(result.ptr - text), length);
  CHECK(value != value);
  CHECK_EQ(hs::copysign(1.0, value), sign);
}
CONSTEXPR_TEST(read_float, not_a_number) {
  reads_nan("nan", 3, 3, 1);
  reads_nan("-NaN", 4, 4, -1);
  reads_nan("nan(", 4, 3, 1);
  reads_nan("nan()", 5, 5, 1);
  reads_nan("nan(a_1Z)", 9, 9, 1);
  reads_nan("nan(a-1)", 8, 3, 1);
  reads_nan("nan(abc", 7, 3, 1);
}

namespace {
template <class T>
constexpr bool reads_back(unsigned row, chars_format format) {
  const T number = hard::number<T>(row);
  char text[400]{};
  const char *const end = hs::to_chars(text, text + 400, number, format).ptr;
  T value = 7;
  const hs::from_chars_result result = hs::from_chars(text, end, value, format);
  return result.ptr == end && result.ec == good && value == number;
}
template <class T, unsigned... Rows> constexpr bool constants_read_back() {
  return ((reads_back<T>(Rows, chars_format::general) &&
           reads_back<T>(Rows, chars_format::hex)) &&
          ...);
}
} // namespace

CONSTEXPR_TEST(read_float, what_was_written) {
  CHECK((constants_read_back<double, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11>()));
  CHECK((constants_read_back<float, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11>()));
}
// A constant has too few steps for so many.
TEST(read_float, everything_that_was_written) {
  for (unsigned row = 0; row < 40000; ++row) {
    CHECK(reads_back<double>(row, chars_format::general));
    CHECK(reads_back<double>(row, chars_format::hex));
    CHECK(reads_back<double>(row, chars_format::fixed));
    CHECK(reads_back<float>(row, chars_format::general));
  }
}

#if STD_HAS_FLOAT_CHARS
namespace {
template <class T> void compare_with_std(const std::string &text) {
  const char *const first = text.data();
  const char *const last = first + text.size();
  for (const int format : {1, 2, 3}) {
    T expected = 7;
    T value = 7;
    const std::from_chars_result end = std::from_chars(
        first, last, expected, static_cast<std::chars_format>(format));
    const hs::from_chars_result result =
        hs::from_chars(first, last, value, static_cast<chars_format>(format));
    CHECK_EQ(result.ptr - first, end.ptr - first);
    CHECK_EQ(static_cast<int>(result.ec), static_cast<int>(end.ec));
    // If the number is out of range, the variable has to stay as it was. That
    // of Visual Studio's std becomes infinity or 0.
    const T wanted = end.ec == std::errc() ? expected : T(7);
    CHECK(value == wanted || (value != value && wanted != wanted));
  }
}

/// The exact middle between a number and the next one has to become the one
/// whose last bit is 0. In the std of Visual Studio 2019 it is the other one at
/// times, so this doesn't ask std.
template <class T> void reads_middle(const std::string &text, T number) {
  const bool is_even = detail::take_apart(number).mantissa % 2 == 0;
  const T nearest = is_even ? number : hs::nextafter(number, 2 * number);
  const bool fits = nearest - nearest == 0;
  const char *const last = text.data() + text.size();
  T value = 7;
  const hs::from_chars_result result = hs::from_chars(text.data(), last, value);
  CHECK(result.ptr == last);
  CHECK(result.ec == (fits ? good : range));
  CHECK_EQ(value, fits ? nearest : T(7));
}

/// The exact text of the middle between a number and the next one, and texts
/// that are a little more and a little less.
template <class T> void compare_middles(unsigned row) {
  const T number = hard::number<T>(row);
  const detail::float_parts<T> parts = detail::take_apart(number);
  char text[1200];
  if (parts.mantissa == 0) {
    return;
  }
  const auto middle = detail::exact_decimal<double>(
      {(2 * parts.mantissa) + 1, parts.exponent - 1}, 900, false);
  char *const end =
      detail::write_digits(text, text + 1200, middle.view(), -1, 'e');
  const std::string exact = (number < 0 ? "-" : "") + std::string(text, end);
  const size_t digits = exact.find('e');
  const std::string exponent = exact.substr(digits);
  const std::string start = exact.substr(0, digits);
  const bool has_point = start.find('.') != std::string::npos;
  reads_middle(exact, number);
  reads_middle(start + (has_point ? "000" : ".000") + exponent, number);
  compare_with_std<T>(start + "0000000000000000000000001" + exponent);
  compare_with_std<T>(start.substr(0, digits - 1) + "49999" + exponent);
  if (start.size() > 20) { // or it is the middle itself
    compare_with_std<T>(start.substr(0, 20) + exponent);
  }
}
} // namespace

// std can't do it in a constant.
TEST(read_float, middles_as_std) {
  for (unsigned row = 0; row < 8000; ++row) {
    compare_middles<double>(row);
    compare_middles<float>(row);
  }
}
TEST(read_float, any_text_as_std) {
  for (unsigned row = 0; row < 60000; ++row) {
    hard::dice random(row);
    std::string text;
    const int kinds = row % 2 == 0 ? 11 : 15;
    for (int length = 1 + random.below(30); length > 0; --length) {
      text += "0123456789.e-+n"[random.below(kinds)];
    }
    compare_with_std<double>(text);
    compare_with_std<float>(text);
  }
}
#endif
} // namespace reading

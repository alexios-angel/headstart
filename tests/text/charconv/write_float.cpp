#include "check.hpp"
#include "hard_numbers.hpp"

#include <limits>
#include <string>

namespace hs = headstart;
using hs::chars_format;

namespace {
constexpr int none = -100; // no precision
constexpr auto plain = static_cast<chars_format>(0);
constexpr auto scientific = chars_format::scientific;
constexpr auto fixed = chars_format::fixed;
constexpr auto general = chars_format::general;
constexpr auto hex = chars_format::hex;

template <class T>
constexpr hs::to_chars_result write(char *first, char *last, T value,
                                    chars_format format, int precision) {
  if (precision != none) {
    return hs::to_chars(first, last, value, format, precision);
  }
  return format == plain ? hs::to_chars(first, last, value)
                         : hs::to_chars(first, last, value, format);
}

/// A number and its text, which is that of GCC 16.
template <class T> struct known {
  T value;
  chars_format format;
  int precision;
  const char *text;
};

template <class T, int Count>
constexpr void write_all(const known<T> (&all)[Count]) {
  for (const known<T> &one : all) {
    int length = 0;
    while (one.text[length] != '\0') {
      ++length;
    }
    char room[80]{};
    char *const first = room + 1;
    // Exactly enough room, and nothing is written behind it.
    const hs::to_chars_result result =
        write(first, first + length, one.value, one.format, one.precision);
    CHECK(result.ec == hs::errc() && result.ptr == first + length);
    CHECK(room[0] == '\0' && first[length] == '\0');
    for (int i = 0; i < length; ++i) {
      CHECK_EQ(first[i], one.text[i]);
    }
    const hs::to_chars_result less =
        write(first, first + length - 1, one.value, one.format, one.precision);
    CHECK(less.ec == hs::errc::value_too_large);
    CHECK(less.ptr == first + length - 1);
  }
}

using limits = std::numeric_limits<double>;
constexpr known<double> shortest_texts[] = {
    {0.0, plain, none, "0"},
    {-0.0, plain, none, "-0"},
    {-0.0, scientific, none, "-0e+00"},
    {1.0, plain, none, "1"},
    {-1.5, plain, none, "-1.5"},
    {0.1, plain, none, "0.1"},
    {0.1, scientific, none, "1e-01"},
    {10000.0, plain, none, "10000"},
    {100000.0, plain, none, "1e+05"},
    {100000.0, general, none, "100000"},
    {123456.0, plain, none, "123456"},
    {1e6, general, none, "1e+06"},
    {1234567.0, general, none, "1.234567e+06"},
    {1234567.0, plain, none, "1234567"},
    {0.001, plain, none, "0.001"},
    {0.0001, plain, none, "1e-04"},
    {0.0001, general, none, "0.0001"},
    {0.00001, general, none, "1e-05"},
    {0.00012, plain, none, "0.00012"},
    {0x1.fffffffffffffp3, plain, none, "15.999999999999998"},
    {1e22, fixed, none, "10000000000000000000000"},
    {1e23, plain, none, "1e+23"},
    {1e23, fixed, none, "99999999999999991611392"},
    {0x1p70, plain, none, "1180591620717411303424"},
    {0x1p70, scientific, none, "1.1805916207174113e+21"},
    {12345678901234567890.0, plain, none, "12345678901234567168"},
    {(limits::max)(), plain, none, "1.7976931348623157e+308"},
    {(limits::min)(), plain, none, "2.2250738585072014e-308"},
    {limits::denorm_min(), plain, none, "5e-324"},
    {0x0.0000000000003p-1022, plain, none, "1.5e-323"},
    // Exponents of two and of three digits.
    {1e99, plain, none, "1e+99"},
    {1e100, plain, none, "1e+100"},
    {1e-99, plain, none, "1e-99"},
    {1e-100, plain, none, "1e-100"},
    // The only two whose last digit isn't certain with a rounded power of ten.
    {0x1.7c0747bd76fa1p-814, plain, none, "1.3588129002659584e-245"},
    {0x1.3de005bd620dfp216, plain, none, "1.3076622631878654e+65"},
    // In the middle between two texts, and to an even last digit.
    {0x1p-24, plain, none, "5.960464477539063e-08"},
    {0x1.4p-21, plain, none, "5.960464477539062e-07"},
};
constexpr known<double> precise_texts[] = {
    {0.0, fixed, 3, "0.000"},
    {-0.0, scientific, 1, "-0.0e+00"},
    {0.0, general, 3, "0"},
    {-1.5, fixed, 0, "-2"},
    {2.5, fixed, 0, "2"},
    {0.5, fixed, 0, "0"},
    {0.25, fixed, 1, "0.2"},
    {9.5, fixed, 0, "10"},
    {9.5, scientific, 0, "1e+01"},
    {99.95, fixed, 1, "100.0"},
    {99.95, general, 3, "100"},
    {99.95, general, 0, "1e+02"},
    {2.5e20, general, 0, "2e+20"},
    {3.5e20, general, 0, "4e+20"},
    {999999.5, general, -1, "1e+06"},
    {999999.5, general, 13, "999999.5"},
    {0.0001, fixed, 3, "0.000"},
    {0.0001, general, 20, "0.00010000000000000000479"},
    {0.0001234, general, 3, "0.000123"},
    {0.1, fixed, 20, "0.10000000000000000555"},
    {0.1, general, 13, "0.1"},
    {1e22, scientific, -5, "1.000000e+22"},
    {1e23, scientific, 20, "9.99999999999999916114e+22"},
    {1e23, fixed, 1, "99999999999999991611392.0"},
    {12345678901234567890.0, general, 20, "12345678901234567168"},
    {(limits::max)(), scientific, 0, "2e+308"},
    {(limits::min)(), scientific, 13, "2.2250738585072e-308"},
    {limits::denorm_min(), scientific, 20, "4.94065645841246544177e-324"},
    {limits::denorm_min(), fixed, 9, "0.000000000"},
};
constexpr known<double> hex_texts[] = {
    {0.0, hex, none, "0p+0"},
    {-0.0, hex, 3, "-0.000p+0"},
    {1.0, hex, none, "1p+0"},
    {-1.5, hex, 0, "-2p+0"},
    {2.5, hex, 0, "1p+1"},
    {0.1, hex, none, "1.999999999999ap-4"},
    {0.1, hex, -3, "1.999999999999ap-4"},
    {0.1, hex, 3, "1.99ap-4"},
    {0.1, hex, 15, "1.999999999999a00p-4"},
    {123456.0, hex, none, "1.e24p+16"},
    {(limits::max)(), hex, none, "1.fffffffffffffp+1023"},
    {(limits::max)(), hex, 1, "2.0p+1023"},
    {limits::denorm_min(), hex, none, "1p-1074"},
    {limits::denorm_min(), hex, 1, "0.0p-1022"},
    {limits::denorm_min(), hex, 13, "0.0000000000001p-1022"},
    {0x0.0000000000003p-1022, hex, none, "1.8p-1073"},
};
constexpr known<double> words[] = {
    {limits::infinity(), plain, none, "inf"},
    {-limits::infinity(), hex, 3, "-inf"},
    {limits::infinity(), fixed, 2, "inf"},
    {limits::quiet_NaN(), plain, none, "nan"},
    {-limits::quiet_NaN(), scientific, none, "-nan"},
    {limits::quiet_NaN(), general, 9, "nan"},
};
constexpr known<float> float_texts[] = {
    {0.1F, plain, none, "0.1"},
    {0.1F, fixed, 13, "0.1000000014901"},
    {0.1F, hex, none, "1.99999ap-4"},
    {16777216.0F, plain, none, "16777216"},
    {16777216.0F, scientific, 3, "1.678e+07"},
    {33554432.0F, general, none, "3.3554432e+07"},
    {3.4028235e38F, plain, none, "3.4028235e+38"},
    {3.4028235e38F, fixed, none, "340282346638528859811704183484516925440"},
    {1e-45F, plain, none, "1e-45"},
    {1e-45F, hex, none, "1p-149"},
    {1e-45F, hex, 7, "0.0000020p-126"},
    {1e-45F, scientific, 9, "1.401298464e-45"},
};
} // namespace

CONSTEXPR_TEST(write_float, shortest) { write_all(shortest_texts); }
CONSTEXPR_TEST(write_float, with_a_precision) { write_all(precise_texts); }
CONSTEXPR_TEST(write_float, in_base_16) { write_all(hex_texts); }
CONSTEXPR_TEST(write_float, words) { write_all(words); }
CONSTEXPR_TEST(write_float, of_type_float) { write_all(float_texts); }

CONSTEXPR_TEST(write_float, without_any_room) {
  char text[2]{'x', 'x'};
  for (const chars_format format : {plain, scientific, fixed, general, hex}) {
    for (const int precision : {none, 0, 20}) {
      const hs::to_chars_result result =
          write(text + 1, text + 1, -1.5, format, precision);
      CHECK(result.ec == hs::errc::value_too_large && result.ptr == text + 1);
      CHECK(text[0] == 'x' && text[1] == 'x');
    }
  }
}
CONSTEXPR_TEST(write_float, with_the_largest_precision) {
  constexpr int most = (std::numeric_limits<int>::max)();
  char text[40]{};
  for (const chars_format format : {scientific, fixed, hex}) {
    CHECK(write(text, text + 40, 1.5, format, most).ec ==
          hs::errc::value_too_large);
  }
  CHECK(write(text, text + 40, 1.5, general, most).ptr == text + 3);
}

namespace {
/// How a row is written: in each format, first without a precision and then
/// with some.
struct form {
  chars_format format;
  int precision;
};
constexpr form form_of(unsigned row, unsigned number) {
  constexpr chars_format formats[] = {plain, scientific, fixed, general, hex};
  if (number < 5) {
    return {formats[number], none};
  }
  constexpr int precisions[] = {0, 2, 6, 14, 16, 17, 18, 19, 25, 40, 120};
  return {formats[(number % 4) + 1], precisions[(row + number / 4) % 11]};
}

/// All texts of a row as one number.
template <class T> constexpr hard::uint64 digest_of(unsigned row) {
  hard::digest all;
  const T value = hard::number<T>(row);
  for (unsigned i = 0; i < 9; ++i) {
    char text[500]{};
    const form how = form_of(row, i);
    const hs::to_chars_result result =
        write(text, text + 500, value, how.format, how.precision);
    all.add(text, result.ptr);
  }
  return all.value;
}
template <class T, unsigned Row>
constexpr hard::uint64 constant_digest = digest_of<T>(Row);

template <class T, unsigned... Rows> void check_constants() {
  int unequal = 0;
  ((unequal += constant_digest<T, Rows> == digest_of<T>(Rows) ? 0 : 1), ...);
  CHECK_EQ(unequal, 0);
}
} // namespace

// The same numbers in a constant and at run time, where other ways are taken.
TEST(write_float, same_in_a_constant) {
  check_constants<double, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14,
                  15>();
  check_constants<float, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14,
                  15>();
}

#if STD_HAS_FLOAT_CHARS
template <class T> static void compare_with_std(unsigned row) {
  const T value = hard::number<T>(row);
  for (unsigned i = 0; i < 25; ++i) {
    const form how = form_of(row, i);
    const auto format = static_cast<std::chars_format>(how.format);
    char expected[500];
    const std::to_chars_result end =
        how.precision != none ? std::to_chars(expected, expected + 500, value,
                                              format, how.precision)
        : i == 0 ? std::to_chars(expected, expected + 500, value)
                 : std::to_chars(expected, expected + 500, value, format);
    char text[500];
    const hs::to_chars_result result =
        write(text, text + 500, value, how.format, how.precision);
    const std::string ours(text, result.ptr);
    const std::string theirs(expected, end.ptr);
    // Some libraries begin the smallest numbers with 0 in base 16, and that
    // isn't the shortest text.
    if (how.format == hex && how.precision == none && theirs.find("0.") <= 1) {
      CHECK(ours.size() <= theirs.size());
    } else {
      CHECK_EQ(ours, theirs);
    }
  }
}
// std can't do it in a constant.
TEST(write_float, same_as_std) {
  for (unsigned row = 0; row < 4000; ++row) {
    compare_with_std<double>(row);
    compare_with_std<float>(row);
  }
}
#endif

// A type that becomes a number is written as one, as with std.
CONSTEXPR_TEST(write_float, of_a_class) {
  struct half {
    constexpr operator double() const { return 0.5; }
  };
  char text[4]{};
  CHECK(hs::to_chars(text, text + 4, half()).ptr == text + 3);
  CHECK_EQ(text[2], '5');
  CHECK(hs::to_chars(text, text + 4, half(), fixed, 1).ptr == text + 3);
}

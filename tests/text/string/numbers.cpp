// Numbers as strings, and strings as numbers.
#include "check.hpp"
#include "same.hpp"

#include <headstart/limits.hpp>
#include <headstart/string.hpp>

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <string>

namespace hs = headstart;

namespace {

enum old_enum { nine = 9 };

template <class T> constexpr T smallest = hs::numeric_limits<T>::min();
template <class T> constexpr T largest = hs::numeric_limits<T>::max();

/// What happens when a function runs: 0 for nothing, or which error.
template <class Act> int error_of(Act act) {
  try {
    static_cast<void>(act());
  } catch (const hs::invalid_argument &) {
    return 1;
  } catch (const hs::out_of_range &) {
    return 2;
  }
  return 0;
}
/// The same for std's functions.
template <class Act> int std_error_of(Act act) {
  try {
    static_cast<void>(act());
  } catch (const std::invalid_argument &) {
    return 1;
  } catch (const std::out_of_range &) {
    return 2;
  }
  return 0;
}

} // namespace

CONSTEXPR_20_TEST(string, whole_numbers_as_text) {
  CHECK(hs::to_string(0) == "0");
  CHECK(hs::to_string(-7) == "-7");
  CHECK(hs::to_string(largest<int>) == "2147483647");
  CHECK(hs::to_string(smallest<int>) == "-2147483648");
  CHECK(hs::to_string(largest<unsigned>) == "4294967295");
  CHECK(hs::to_string(99999999999999LL) == "99999999999999");
  CHECK(hs::to_string(-99999999999999LL) == "-99999999999999");
  CHECK(hs::to_string(100000000000000LL) == "100000000000000");
  CHECK(hs::to_string(-100000000000000LL) == "-100000000000000");
  CHECK(hs::to_string(smallest<long long>) == "-9223372036854775808");
  CHECK(hs::to_string(largest<unsigned long long>) == "18446744073709551615");
  CHECK(hs::to_string(12UL) == "12" && hs::to_string(-12L) == "-12");
#ifdef __SIZEOF_INT128__
  CHECK(hs::to_string(hs::detail::int128{-1000000000000} * 1000000000001) ==
        "-1000000000001000000000000");
#endif
  CHECK(hs::to_wstring(-120) == L"-120");
  CHECK(hs::to_wstring(largest<unsigned long long>) == L"18446744073709551615");
}

// Small types and enums turn into an int first, also in std.
CONSTEXPR_20_TEST(string, what_turns_into_a_number_as_text) {
  CHECK(hs::to_string('a') == "97");
  CHECK(hs::to_string(true) == "1");
  CHECK(hs::to_string(static_cast<short>(-3)) == "-3");
  CHECK(hs::to_string(nine) == "9");
}

CONSTEXPR_20_TEST(string, floating_point_as_text) {
#if HEADSTART_STANDARD > 202302L
  CHECK(hs::to_string(0.5) == "0.5");
  CHECK(hs::to_string(0.1F) == "0.1");
  CHECK(hs::to_string(1e100) == "1e+100");
  CHECK(hs::to_wstring(-2.0) == L"-2");
#else
  CHECK(hs::to_string(0.5) == "0.500000");
  CHECK(hs::to_string(0.1F) == "0.100000");
  CHECK(hs::to_string(1e22) == "10000000000000000000000.000000");
  CHECK(hs::to_wstring(-2.0) == L"-2.000000");
#endif
}
TEST(string, the_longest_number_as_text) {
  const double most = smallest<double> - largest<double>;
  CHECK_EQ(hs::to_string(most).size(),
           HEADSTART_STANDARD > 202302L ? 24U : 317U);
  CHECK(hs::stod(hs::to_string(most)) == -largest<double>);
}

CONSTEXPR_TEST(string, text_as_whole_numbers) {
  CHECK_EQ(hs::stoi("42"), 42);
  CHECK_EQ(hs::stoi(" \t\n\v\f\r-42 apples"), -42);
  CHECK_EQ(hs::stoi("+0007"), 7);
  CHECK_EQ(hs::stoi("2147483647"), largest<int>);
  CHECK_EQ(hs::stoi("-2147483648"), smallest<int>);
  CHECK_EQ(hs::stoll("-9223372036854775808"), smallest<long long>);
  CHECK_EQ(hs::stoull("18446744073709551615"), largest<unsigned long long>);
  CHECK_EQ(hs::stol("-12") + 0L, -12L);
  CHECK_EQ(hs::stoul("-1"), largest<unsigned long>);
  CHECK_EQ(hs::stoi(L"-42 apples"), -42);
  CHECK_EQ(hs::stol(L"1") + hs::stoll(L"2"), 3);
  CHECK_EQ(hs::stoul(L"1") + hs::stoull(L"2"), 3U);
}
CONSTEXPR_TEST(string, text_as_numbers_of_other_bases) {
  CHECK_EQ(hs::stoi("ff", nullptr, 16), 255);
  CHECK_EQ(hs::stoi("-0XfF", nullptr, 16), -255);
  CHECK_EQ(hs::stoi("0x1f", nullptr, 0), 31);
  CHECK_EQ(hs::stoi("017", nullptr, 0), 15);
  CHECK_EQ(hs::stoi("0b101", nullptr, 0), 5);
  CHECK_EQ(hs::stoi("0B11", nullptr, 2), 3);
  CHECK_EQ(hs::stoi("19", nullptr, 0), 19);
  CHECK_EQ(hs::stoi("0", nullptr, 0), 0);
  CHECK_EQ(hs::stoi("zZ", nullptr, 36), 35 * 36 + 35);
  CHECK_EQ(hs::stoi(L"0x\u00ff", nullptr, 16), 0); // no digit, only a letter
  CHECK_EQ(hs::stoi(L"1\u0131", nullptr, 16), 1);  // '1' in its lower byte
}

namespace {
/// How many characters belong to the number.
template <class Text> constexpr hs::size_t count_of(Text text, int base = 10) {
  hs::size_t count = 99;
  static_cast<void>(hs::stoi(text, &count, base));
  return count;
}
template <class Text> constexpr hs::size_t float_count_of(Text text) {
  hs::size_t count = 99;
  static_cast<void>(hs::stod(text, &count));
  return count;
}
} // namespace
CONSTEXPR_TEST(string, where_a_number_ends) {
  CHECK_EQ(count_of("  12a"), 4U);
  CHECK_EQ(count_of(hs::string_view("12\0"
                                    "3",
                                    4)),
           2U);
  CHECK_EQ(count_of("0x"), 1U);
  CHECK_EQ(count_of("0x", 16), 1U); // no digits behind the x
  CHECK_EQ(count_of("0xg", 16), 1U);
  CHECK_EQ(count_of("0xg", 0), 1U);
  CHECK_EQ(count_of("0b2", 0), 1U);
  CHECK_EQ(count_of("0b1", 16), 3U); // here b is a digit
  CHECK_EQ(count_of("0x1", 8), 1U);
  CHECK_EQ(count_of(hs::string_view("0x1", 2), 16), 1U);
  CHECK_EQ(float_count_of(" -1.5e3x"), 7U);
  CHECK_EQ(float_count_of("1e"), 1U);
  CHECK_EQ(float_count_of("0x"), 1U);
  CHECK_EQ(float_count_of("0x.8p1"), 6U);
  CHECK_EQ(float_count_of("0xp1"), 1U);
  CHECK_EQ(float_count_of("0xinf"), 1U); // Words have no 0x in front.
  CHECK_EQ(float_count_of("-0XNAN(1)"), 2U);
  CHECK_EQ(float_count_of("0x.inf"), 1U);
  CHECK_EQ(float_count_of("0xfinf"), 3U);
  CHECK_EQ(float_count_of("INFinity"), 8U);
}
// A letter of another alphabet can have one of ours in its lower byte.
CONSTEXPR_TEST(string, only_our_letters_belong_to_a_number) {
  CHECK_EQ(float_count_of(L"1E5"), 3U);
  CHECK_EQ(float_count_of(L"1\u01655"), 1U);
  CHECK_EQ(float_count_of(L"1\u01455"), 1U);
  CHECK_EQ(float_count_of(L"0x1P5"), 5U);
  CHECK_EQ(float_count_of(L"0x1\u01705"), 3U);
  CHECK_EQ(float_count_of(L"Infinity"), 8U);
  CHECK_EQ(float_count_of(L"inf\u0169nity"), 3U);
}

CONSTEXPR_TEST(string, text_as_floating_point) {
  CHECK(hs::stod("0.5") == 0.5);
  CHECK(hs::stod("  +1e2") == 100.0);
  CHECK(hs::stod("-0x1.8p1") == -3.0);
  CHECK(hs::stod("0x.8") == 0.5);
  CHECK(hs::stod("-inf") == -hs::numeric_limits<double>::infinity());
  CHECK(hs::stod(L"2.25") == 2.25);
  CHECK(hs::stod(L"2.5\u0131") == 2.5); // '1' in its lower byte
  // An i386 would compare with the 80 bits that it has of 0.1F.
  constexpr float tenth = 0.1F;
  CHECK(hs::stof("0.1") == tenth);
  CHECK(hs::stof(L"-3") == -3.0F);
  CHECK(hs::stod("0") == 0.0);
}

TEST(string, texts_without_a_number) {
  for (const char *text : {"", " ", "-", "+-1", "- 1", "x1", ".", "e1"}) {
    CHECK_EQ(error_of([&] { return hs::stoi(text); }), 1);
    CHECK_EQ(error_of([&] { return hs::stod(text); }), 1);
  }
  CHECK_EQ(error_of([] { return hs::stoi("8", nullptr, 8); }), 1);
  CHECK_EQ(error_of([] { return hs::stoi(hs::string_view()); }), 1);
  // The lower bytes of these are "inf" and "nan".
  CHECK_EQ(error_of([] { return hs::stod(L"\u0169\u016e\u0166"); }), 1);
  CHECK_EQ(error_of([] { return hs::stod(L"\u016e\u0161\u016e"); }), 1);
}
TEST(string, numbers_that_are_too_large) {
  CHECK_EQ(error_of([] { return hs::stoi("2147483648"); }), 2);
  CHECK_EQ(error_of([] { return hs::stoi("-2147483649"); }), 2);
  CHECK_EQ(error_of([] { return hs::stoi("-ffffffff", nullptr, 16); }), 2);
  CHECK_EQ(error_of([] { return hs::stoll("9223372036854775808"); }), 2);
  CHECK_EQ(error_of([] { return hs::stoull("18446744073709551616"); }), 2);
  CHECK_EQ(error_of([] { return hs::stoull("-18446744073709551616"); }), 2);
  CHECK_EQ(error_of([] { return hs::stod("1e999"); }), 2);
  CHECK_EQ(error_of([] { return hs::stod("-1e-999"); }), 2);
  CHECK_EQ(error_of([] { return hs::stof("1e39"); }), 2);
  hs::size_t count = 7;
  CHECK_EQ(error_of([&] { return hs::stoi("99999999999", &count); }), 2);
  CHECK_EQ(count, 7U);
}

namespace {
/// Whether both libraries read the same from a text, or fail in the same way.
/// After a failure the count stays as it was, but libc++'s stoi() writes it
/// before it sees that a number is too large for an int.
template <class Ours, class Theirs>
bool same_answer(const std::string &text, int base, Ours ours, Theirs theirs) {
  hs::size_t count = 0;
  std::size_t std_count = 0;
  decltype(ours(hs::string_view(), &count, base)) value = 0;
  decltype(theirs(text, &std_count, base)) std_value = 0;
  const hs::string_view view(text.data(), text.size());
  const int error = error_of([&] { return value = ours(view, &count, base); });
  const int std_error =
      std_error_of([&] { return std_value = theirs(text, &std_count, base); });
  const bool same =
      error == std_error && count == (error == 0 ? std_count : 0) &&
      (value == std_value || (value != value && std_value != std_value));
  if (!same) {
    std::printf("\"%s\" with base %d is different\n", text.c_str(), base);
  }
  return same;
}

/// A text that looks like a number, most of the time.
std::string some_text(same::random &r, const char *letters, unsigned count) {
  static const char *const starts[] = {"", "", "", " ", "\t-", "-", "+", "0x"};
  std::string text = starts[r.below(8)];
  for (unsigned i = r.below(21); i != 0; --i) {
    text += letters[r.below(count)];
  }
  return text;
}

/// The text for std. If no digit is behind "0x", the number is 0 and ends in
/// front of the x. Visual Studio's library finds no number there, so it gets
/// another letter in place of the x.
std::string for_std(std::string text, [[maybe_unused]] int base) {
#if defined(_MSC_VER)
  const std::size_t x = text.find('x');
  if ((base == 0 || base == 16) && x != std::string::npos &&
      std::isxdigit(static_cast<unsigned char>(text[x + 1])) == 0) {
    text[x] = 'z';
  }
#endif
  return text;
}
} // namespace

#define HEADSTART_READS_THE_SAME(name)                                         \
  same_answer(                                                                 \
      text, base,                                                              \
      [](hs::string_view t, hs::size_t *n, int b) {                            \
        return hs::name(t, n, b);                                              \
      },                                                                       \
      [](const std::string &t, std::size_t *n, int b) {                        \
        return std::name(for_std(t, b), n, b);                                 \
      })
// Without b, because C's functions only know 0b since C23.
TEST(string, whole_numbers_are_the_same_as_in_std) {
  same::random r(1);
  for (int i = 0; i < 20000; ++i) {
    static const int bases[] = {10, 10, 10, 16, 16, 0, 8, 36, 7, 3};
    const int base = bases[r.below(10)];
    const std::string text =
        base == 10 ? some_text(r, "0123456789012345678901234567890-x", 33)
                   : some_text(r, "0123456701234567890acdefACDEFxz-", 32);
    CHECK(HEADSTART_READS_THE_SAME(stoi));
    CHECK(HEADSTART_READS_THE_SAME(stol));
    CHECK(HEADSTART_READS_THE_SAME(stoll));
    CHECK(HEADSTART_READS_THE_SAME(stoul));
    CHECK(HEADSTART_READS_THE_SAME(stoull));
  }
}
TEST(string, floating_point_is_the_same_as_in_std) {
  same::random r(2);
  for (int i = 0; i < 20000; ++i) {
    const std::string text = some_text(r, "01234567890123456789...ee+-", 27);
    const auto ours = [](hs::string_view t, hs::size_t *n, int) {
      return hs::stod(t, n);
    };
    const auto theirs = [](const std::string &t, std::size_t *n, int) {
      return std::stod(t, n);
    };
    // glibc calls it an error if a number is so small that it has fewer digits
    // than others, and Headstart gives the number.
    const double value = std::fabs(std::strtod(text.c_str(), nullptr));
    CHECK((value > 0 && value < smallest<double>) ||
          same_answer(text, 0, ours, theirs));
  }
}
TEST(string, texts_of_numbers_are_the_same_as_in_std) {
  same::random r(3);
  for (int i = 0; i < 20000; ++i) {
    const unsigned long long bits =
        (static_cast<unsigned long long>(r.below(~0U)) << 32U | r.below(~0U)) >>
        r.below(64);
    const auto number = static_cast<long long>(bits);
    CHECK(hs::to_string(number) == std::to_string(number).c_str());
    CHECK(hs::to_string(-number) == std::to_string(-number).c_str());
    CHECK(hs::to_string(bits) == std::to_string(bits).c_str());
    CHECK(hs::to_string(static_cast<int>(bits)) ==
          std::to_string(static_cast<int>(bits)).c_str());
#if HEADSTART_STANDARD <= 202302L
    const double value =
        static_cast<double>(number) * (r.below(2) == 0 ? 1e-9 : 1e30);
    CHECK(hs::to_string(value) == std::to_string(value).c_str());
#endif
  }
}

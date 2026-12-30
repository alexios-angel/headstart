#include "check.hpp"

#include <headstart/charconv.hpp>

#include <charconv>
#include <limits>
#include <string>
#include <string_view>

namespace hs = headstart;

template <class T>
constexpr void reads(std::string_view text, int base, T value, size_t length) {
  T got = 77;
  const char *const end = text.data() + text.size();
  const auto all = hs::from_chars(text.data(), end, got, base);
  CHECK(all.ec == hs::errc());
  CHECK(all.ptr == text.data() + length);
  CHECK(got == value);
}
template <class T>
constexpr void fails(std::string_view text, int base, hs::errc why,
                     size_t length) {
  T got = 77;
  const char *const end = text.data() + text.size();
  const auto all = hs::from_chars(text.data(), end, got, base);
  CHECK(all.ec == why);
  CHECK(all.ptr == text.data() + length);
  CHECK(got == 77);
}

CONSTEXPR_TEST(read_whole, decimal) {
  reads("0", 10, 0, 1);
  reads("-0", 10, 0, 2);
  reads("007", 10, 7, 3);
  reads("-12x", 10, -12, 3);
  reads("12 ", 10, 12, 2);
  reads("12345678", 10, 12345678, 8);
  reads("123456789", 10, 123456789U, 9);
  reads("0000000000000000000000000000012", 10, 12, 31);
  reads<signed char>("-128", 10, -128, 4);
  reads<unsigned char>("255", 10, 255, 3);
  reads<short>("-32768", 10, -32768, 6);
  reads("2147483647", 10, 2147483647, 10);
  reads("-2147483648", 10, (std::numeric_limits<int>::min)(), 11);
  reads("9223372036854775807", 10, (std::numeric_limits<long long>::max)(), 19);
  reads("-9223372036854775808", 10, (std::numeric_limits<long long>::min)(),
        20);
  reads("18446744073709551615", 10, ~0ULL, 20);
}

CONSTEXPR_TEST(read_whole, other_bases) {
  reads("101", 2, 5, 3);
  reads("102", 2, 2, 2);
  reads("-Ff", 16, -255, 3);
  reads("fg", 16, 15, 1);
  reads("0x10", 16, 0, 1);
  reads("zZ", 36, 1295, 2);
  reads("778", 8, 63, 2);
  reads("ffffffffffffffff", 16, ~0ULL, 16);
  reads("3w5e11264sgsf", 36, ~0ULL, 13);
}

CONSTEXPR_TEST(read_whole, no_number) {
  const auto why = hs::errc::invalid_argument;
  fails<int>("", 10, why, 0);
  fails<int>("-", 10, why, 0);
  fails<int>("+1", 10, why, 0);
  fails<int>(" 1", 10, why, 0);
  fails<int>("--1", 10, why, 0);
  fails<int>("-x", 10, why, 0);
  fails<int>("z", 35, why, 0);
  fails<unsigned>("-1", 10, why, 0);
}

CONSTEXPR_TEST(read_whole, too_large) {
  const auto why = hs::errc::result_out_of_range;
  fails<signed char>("128", 10, why, 3);
  fails<signed char>("-129", 10, why, 4);
  fails<unsigned char>("256", 10, why, 3);
  fails<int>("2147483648", 10, why, 10);
  fails<int>("-2147483649", 10, why, 11);
  fails<int>("99999999999999999999999999x", 10, why, 26);
  fails<long long>("9223372036854775808", 10, why, 19);
  fails<long long>("-9223372036854775809", 10, why, 20);
  fails<unsigned long long>("18446744073709551616", 10, why, 20);
  fails<unsigned long long>("184467440737095516160", 10, why, 21);
  fails<unsigned long long>("10000000000000000", 16, why, 17);
}

CONSTEXPR_TEST(read_whole, digits_that_always_fit) {
  for (unsigned base = 2; base <= 36; ++base) {
    const int sure = hs::detail::sure_digits[base - 2];
    hs::detail::uint64 power = 1; // base^sure is at most 2^64
    for (int i = 1; i < sure; ++i) {
      CHECK(!hs::detail::append_digits(power, base, 0));
    }
    CHECK(!hs::detail::append_digits(power, base, 0) || power == 0);
    CHECK(power == 0 || hs::detail::append_digits(power, base, 0));
  }
}

CONSTEXPR_TEST(read_whole, value_of_each_character) {
  static_assert(sizeof(hs::detail::digit_values) == 256 + 1);
  for (int c = 0; c < 256; ++c) {
    const int value = c >= '0' && c <= '9'   ? c - '0'
                      : c >= 'a' && c <= 'z' ? c - 'a' + 10
                      : c >= 'A' && c <= 'Z' ? c - 'A' + 10
                                             : 36;
    CHECK_EQ(int{hs::detail::digit_values[c]}, value);
  }
}

#ifdef __SIZEOF_INT128__
CONSTEXPR_TEST(read_whole, of_128_bits) {
  using hs::detail::int128;
  using hs::detail::uint128;
  const auto why = hs::errc::result_out_of_range;
  reads("340282366920938463463374607431768211455", 10, ~uint128(0), 39);
  fails<uint128>("340282366920938463463374607431768211456", 10, why, 39);
  fails<uint128>("1000000000000000000000000000000000000000", 10, why, 40);
  reads("-170141183460469231731687303715884105728", 10,
        static_cast<int128>(uint128(1) << 127U), 40);
  fails<int128>("170141183460469231731687303715884105728", 10, why, 39);
  reads("100000000000000000", 16, uint128(1) << 68U, 18);
  reads("00000000000000000000000000000000000000000000000000000000012", 10,
        uint128(12), 59);
}
#endif

template <class T> static void same_as_std(const std::string &text, int base) {
  // A copy without anything behind it, so that a sanitizer sees it if one
  // character too many is read.
  const std::string_view all = text;
  char *const copy = new char[all.size()];
  for (size_t i = 0; i < all.size(); ++i) {
    copy[i] = all[i];
  }
  const char *const end = copy + all.size();
  T a = 77;
  T b = 77;
  const auto ours = hs::from_chars(copy, end, a, base);
  const auto theirs = std::from_chars(copy, end, b, base);
  CHECK_EQ(ours.ptr - copy, theirs.ptr - copy);
  CHECK_EQ(static_cast<int>(ours.ec), static_cast<int>(theirs.ec));
  CHECK_EQ(a, b);
  delete[] copy;
}
static void same_for_all(const std::string &text, int base) {
  same_as_std<signed char>(text, base);
  same_as_std<unsigned char>(text, base);
  same_as_std<char>(text, base);
  same_as_std<short>(text, base);
  same_as_std<unsigned short>(text, base);
  same_as_std<int>(text, base);
  same_as_std<unsigned>(text, base);
  same_as_std<long>(text, base);
  same_as_std<unsigned long>(text, base);
  same_as_std<long long>(text, base);
  same_as_std<unsigned long long>(text, base);
}

// These only run, because std::from_chars isn't constexpr before C++23.
TEST(read_whole, any_text) {
  unsigned long long random = 1;
  const auto below = [&](unsigned count) {
    random = random * 0xd1342543de82ef95 + 1;
    return static_cast<unsigned>((random >> 32U) % count);
  };
  for (int i = 0; i < 300000; ++i) {
    const int base = i % 2 == 0 ? 10 : 2 + static_cast<int>(below(35));
    std::string text;
    if (below(3) == 0) {
      text += '-';
    }
    const unsigned length = below(26);
    // Mostly digits, so that most texts are a number, up to any other byte.
    for (unsigned k = 0; k < length; ++k) {
      text += static_cast<char>(below(30) == 0 ? below(256)
                                               : unsigned{'0'} + below(10));
    }
    if (base > 10 && !text.empty()) {
      text[below(static_cast<unsigned>(text.size()))] =
          static_cast<char>((below(2) == 0 ? 'a' : 'A') + below(26));
    }
    same_for_all(text, base);
  }
}

static void around(unsigned long long limit, int base) {
  for (unsigned long long value = limit - 40; value != limit + 40; ++value) {
    char text[80];
    char *const end = std::to_chars(text, text + 80, value, base).ptr;
    same_for_all(std::string(text, end), base);
    same_for_all("-" + std::string(text, end), base);
    same_for_all(std::string(text, end) + "0", base);
  }
}
TEST(read_whole, around_the_limits) {
  for (int base = 2; base <= 36; ++base) {
    for (const int bits : {7, 8, 15, 16, 31, 32, 63}) {
      around(1ULL << bits, base);
    }
    around(0, base); // where the types of 64 bits end
  }
}

template <class T>
static void known_text(const char *first, const char *last, int base) {
  T a = 77;
  T b = 77;
  const auto ours = hs::from_chars(first, last, a, base);
  const auto theirs = std::from_chars(first, last, b, base);
  CHECK(ours.ptr == theirs.ptr);
  CHECK_EQ(static_cast<int>(ours.ec), static_cast<int>(theirs.ec));
  CHECK_EQ(a, b);
}

// A compiler that knows the text may work out the answer itself, and some of
// them make mistakes when the text doesn't begin at its beginning.
TEST(read_whole, known_text_from_any_place) {
  const char text[] = "-9223372036854775808 1234567890123456 -12345678 7f";
  for (size_t from = 0; from < sizeof(text); ++from) {
    known_text<int>(text + from, text + sizeof(text) - 1, 10);
    known_text<long long>(text + from, text + sizeof(text) - 1, 10);
    known_text<long long>(text + from, text + sizeof(text) - 1, 16);
  }
  known_text<long long>(text + 1, text + 20, 10);
  known_text<long long>(text + 2, text + 20, 10);
  known_text<int>(text + 22, text + 30, 10);
  known_text<unsigned long long>(text + 21, text + 37, 16);
  known_text<int>(text + 38, text + 47, 10);
  known_text<int>(text + 48, text + 50, 16);
}

TEST(read_whole, every_byte_ends_a_number) {
  for (int byte = 0; byte < 256; ++byte) {
    for (size_t place = 0; place < 20; ++place) {
      std::string text = "12345678901234567890";
      text[place] = static_cast<char>(byte);
      same_as_std<long long>(text, 10);
      same_as_std<long long>(text, 36);
      same_as_std<long long>(text, 16);
    }
  }
}

#include "check.hpp"

#include <headstart/detail/digits.hpp>

#include <string>

namespace detail = headstart::detail;

CONSTEXPR_TEST(digits, count) {
  CHECK_EQ(detail::count_digits(0), 1);
  detail::uint64 power = 1;
  for (int digits = 1; digits < 20; ++digits) {
    CHECK_EQ(detail::count_digits(power), digits);
    power *= 10;
    CHECK_EQ(detail::count_digits(power - 1), digits);
  }
  CHECK_EQ(detail::count_digits(power), 20);
  CHECK_EQ(detail::count_digits(~detail::uint64(0)), 20);
}

CONSTEXPR_TEST(digits, tables) {
  for (int i = 0; i < 100; ++i) {
    CHECK_EQ(detail::digit_pairs[2 * i], '0' + i / 10);
    CHECK_EQ(detail::digit_pairs[2 * i + 1], '0' + i % 10);
    CHECK_EQ(detail::leading_pairs[2 * i], i < 10 ? '0' + i : '0' + i / 10);
    CHECK_EQ(detail::leading_pairs[2 * i + 1], i < 10 ? ' ' : '0' + i % 10);
  }
  detail::uint64 power = 1;
  for (const detail::uint64 one : detail::powers_of_10) {
    CHECK_EQ(one, power);
    power *= 10;
  }
}

static std::string written(detail::uint64 value) {
  char text[24];
  for (char &c : text) {
    c = '~';
  }
  char *const end = detail::write_number(text + 1, value);
  // It keeps to its place.
  CHECK_EQ(text[0], '~');
  for (const char *c = end; c != text + 24; ++c) {
    CHECK_EQ(*c, '~');
  }
  return std::string(text + 1, end);
}

// It only runs: a constant goes another way, which charconv's tests look at.
TEST(digits, write_number) {
  detail::uint64 random = 1;
  for (int i = 0; i < 2000000; ++i) {
    random = random * 0xd1342543de82ef95 + 1;
    const detail::uint64 value = random >> (i % 64);
    CHECK_EQ(written(value), std::to_string(value));
  }
  // The numbers around each power of 10, and all small ones.
  for (const detail::uint64 power : detail::powers_of_10) {
    for (detail::uint64 value = power - (power < 2000 ? power : 2000);
         value < power + 2000; ++value) {
      CHECK_EQ(written(value), std::to_string(value));
    }
  }
  CHECK_EQ(written(~detail::uint64(0)), "18446744073709551615");
}

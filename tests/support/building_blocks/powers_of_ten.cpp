// The table of the powers of ten, entry by entry, against exact numbers, and
// how a product with one of them is rounded.
#include "check.hpp"

#include <headstart/detail/powers_of_ten.hpp>

namespace {
using headstart::detail::log2_of_power;
using headstart::detail::power_of_ten;
using headstart::detail::wide_number;

/// A whole number of up to 1344 bits, the lowest word first.
struct large {
  unsigned words[42]{};

  constexpr explicit large(wide_number x) {
    words[0] = static_cast<unsigned>(x.low);
    words[1] = static_cast<unsigned>(x.low >> 32U);
    words[2] = static_cast<unsigned>(x.high);
    words[3] = static_cast<unsigned>(x.high >> 32U);
  }
  constexpr void multiply(unsigned factor, int times) {
    for (; times > 0; --times) {
      unsigned long long carry = 0;
      for (unsigned &word : words) {
        carry += static_cast<unsigned long long>(word) * factor;
        word = static_cast<unsigned>(carry);
        carry >>= 32U;
      }
    }
  }
  constexpr void double_it(int times) {
    multiply(65536, times / 16);
    multiply(2, times % 16);
  }
  constexpr bool operator<(const large &other) const {
    int i = 41;
    while (i > 0 && words[i] == other.words[i]) {
      --i;
    }
    return words[i] < other.words[i];
  }
};

/// Whether the entry is 10^exponent * 2^shift, rounded up to a whole number.
constexpr bool is_right(int exponent) {
  const wide_number entry = power_of_ten(exponent);
  const int shift = 127 - log2_of_power(exponent);
  const unsigned long long borrow = entry.low == 0 ? 1 : 0;
  large mine(entry);
  large below({entry.high - borrow, entry.low - 1});
  large right({0, 1});
  // Both sides are multiplied by the same, until all are whole.
  if (exponent < 0) {
    mine.multiply(10, -exponent);
    below.multiply(10, -exponent);
  } else {
    right.multiply(10, exponent);
    mine.double_it(-shift);
    below.double_it(-shift);
  }
  right.double_it(shift);
  return entry.high >> 63U == 1 && below < right && !(mine < right);
}
} // namespace

// A constant has too few steps for all of them.
TEST(powers_of_ten, all_are_right) {
  for (int exponent = -342; exponent <= 324; ++exponent) {
    CHECK(is_right(exponent));
  }
}

CONSTEXPR_TEST(powers_of_ten, some_in_a_constant) {
  CHECK(is_right(-28));
  CHECK(is_right(0));
  CHECK(is_right(23));
  CHECK_EQ(power_of_ten(-342).high >> 32U, 0xeef453d6ULL);
  CHECK_EQ(power_of_ten(324).high >> 32U, 0x9e19db92ULL);
}

// Four bits go. What stays of 0x4 is even, and what stays of 0x5 is odd.
CONSTEXPR_TEST(powers_of_ten, rounds_a_product) {
  using headstart::detail::round_product;
  CHECK_EQ(round_product({0x47, 9, 9, 0, false}, 4, 0), 0);
  CHECK_EQ(round_product({0x49, 0, 0, 0, false}, 4, 0), 1);
  CHECK_EQ(round_product({0x48, 1, 0, 0, false}, 4, 0), 1);
  // In the middle: exactly there, a little above it, or nobody knows.
  CHECK_EQ(round_product({0x48, 0, 0, 0, true}, 4, 0), 0);
  CHECK_EQ(round_product({0x58, 0, 0, 0, true}, 4, 0), 1);
  CHECK_EQ(round_product({0x48, 0, 1, 0, true}, 4, 0), 1);
  CHECK_EQ(round_product({0x48, 0, 1, 0, false}, 4, 0), -1);
  // `high` can be 1 or 2 larger.
  CHECK_EQ(round_product({0x47, 0, 0, 0, true}, 4, 1), 0);
  CHECK_EQ(round_product({0x47, 0, 0, 0, true}, 4, 2), -1);
  // All 64 bits go.
  constexpr auto half = 0x8000000000000000;
  CHECK_EQ(round_product({half, 0, 0, 0, true}, 64, 0), 0);
  CHECK_EQ(round_product({half, 0, 1, 0, true}, 64, 0), 1);
}

CONSTEXPR_TEST(powers_of_ten, rounds_roughly) {
  using headstart::detail::round_roughly;
  CHECK_EQ(round_roughly(0x46, 4), 0);
  CHECK_EQ(round_roughly(0x47, 4), -1);
  CHECK_EQ(round_roughly(0x48, 4), -1);
  CHECK_EQ(round_roughly(0x49, 4), 1);
  CHECK_EQ(round_roughly(0x7ffffffffffffffe, 64), 0);
  CHECK_EQ(round_roughly(0x8000000000000001, 64), 1);
}

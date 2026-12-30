#include "check.hpp"

#include <headstart/detail/wide_multiply.hpp>

namespace detail = headstart::detail;
using number = unsigned long long;

constexpr number all_ones = ~number(0);

constexpr void product(number a, number b, number high, number low) {
  const detail::wide_number one = detail::multiply_wide(a, b);
  CHECK_EQ(one.high, high);
  CHECK_EQ(one.low, low);
  // The way of compilers without a type of 128 bits.
  const detail::wide_number two = detail::multiply_halves(a, b);
  CHECK_EQ(two.high, high);
  CHECK_EQ(two.low, low);
}

CONSTEXPR_TEST(wide_multiply, carries) {
  product(0, all_ones, 0, 0);
  product(1, all_ones, 0, all_ones);
  product(2, all_ones, 1, all_ones - 1);
  product(all_ones, all_ones, all_ones - 1, 1);
  product(1ULL << 32, 1ULL << 32, 1, 0);
  product(0xffffffff, 0x100000001, 0, all_ones);
  product(0x123456789abcdef0, 0xfedcba9876543210, 0x121fa00ad77d7422,
          0x236d88fe5618cf00);
}

#ifdef __SIZEOF_INT128__
CONSTEXPR_TEST(wide_multiply, by_hand) {
  number a = 0x9e3779b97f4a7c15;
  number b = 0xd1b54a32d192ed03;
  for (int i = 0; i < 300; ++i) {
    const auto all = static_cast<detail::uint128>(a) * b;
    product(a, b, static_cast<number>(all >> 64U), static_cast<number>(all));
    // Every size takes part, because the shift takes bits away.
    a = (a * 0xd1b54a32d192ed03 + 1) >> (i % 64);
    b = b * 0x9e3779b97f4a7c15 + 1;
  }
}
#endif

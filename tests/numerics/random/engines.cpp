#include "check.hpp"

#include <headstart/random.hpp>

namespace hs = headstart;

namespace {

/// The number that an engine gives after so many others.
template <class Engine> constexpr auto number_after(unsigned long long count) {
  Engine engine;
  for (; count > 0; --count) {
    engine();
  }
  return engine();
}

/// A number of 128 bits, and what it is divided by.
struct division {
  unsigned long long high;
  unsigned long long low;
  unsigned long long divisor;
};

} // namespace

// The standard names the 10,000th number of each engine.
CONSTEXPR_TEST(random, mt19937) {
  CHECK_EQ(number_after<hs::mt19937>(9999), 4123659995U);
}
CONSTEXPR_TEST(random, mt19937_64) {
  CHECK_EQ(number_after<hs::mt19937_64>(9999), 9981545732273789042U);
}
CONSTEXPR_TEST(random, minstd_rand) {
  CHECK_EQ(number_after<hs::minstd_rand0>(9999), 1043618065U);
  CHECK_EQ(number_after<hs::minstd_rand>(9999), 399268537U);
  CHECK_EQ(number_after<hs::default_random_engine>(9999), 399268537U);
}
CONSTEXPR_TEST(random, ranlux24_base) {
  CHECK_EQ(number_after<hs::ranlux24_base>(9999), 7937952U);
}
CONSTEXPR_TEST(random, ranlux48_base) {
  CHECK_EQ(number_after<hs::ranlux48_base>(9999), 61839128582725U);
}
CONSTEXPR_TEST(random, knuth_b) {
  CHECK_EQ(number_after<hs::knuth_b>(9999), 1112339016U);
}
// These two take 97,000 and 354,000 numbers of another engine, which is more
// than clang does in one constant.
TEST(random, ranlux24_and_48) {
  CHECK_EQ(number_after<hs::ranlux24>(9999), 9901578U);
  CHECK_EQ(number_after<hs::ranlux48>(9999), 249142670248501U);
}
CONSTEXPR_TEST(random, first_blocks_of_ranlux) {
  CHECK_EQ(number_after<hs::ranlux24>(23),
           number_after<hs::ranlux24_base>(223));
  CHECK_EQ(number_after<hs::ranlux48>(11),
           number_after<hs::ranlux48_base>(389));
}
// The first guess of a digit is one too many here, then two, and in the other
// rows it has more than 32 bits.
CONSTEXPR_TEST(random, divide_128_bits) {
  const division rows[] = {
      {0x7fffff713b71b9b3, 0xd0eda82f00000001, 0x800000008a6a63ec},
      {0x934f0689f3a3802e, 0x0000000000000001, 0x934f069bffffffff},
      {0x80000000fffffffd, 0x1738f7d900000001, 0x80000000ffffffff},
      {0xcc5134981475efbd, 0x0000000000000001, 0xcc513498ffffffff},
  };
  for (const division &row : rows) {
    const auto result =
        hs::detail::divide_wide({row.high, row.low}, row.divisor);
    const auto back = hs::detail::append_digit({0, result.quotient},
                                               row.divisor, result.rest);
    CHECK(result.rest < row.divisor);
    CHECK(back.high == row.high && back.low == row.low);
  }
}

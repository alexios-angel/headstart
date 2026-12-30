// gcd, lcm, midpoint and the functions that stop at the end of a type.
#include "check.hpp"

#include <headstart/cstdint.hpp>
#include <headstart/numeric.hpp>

#include <limits>
#include <numeric>

namespace hs = headstart;

CONSTEXPR_TEST(numeric, finds_common_divisors) {
  CHECK_EQ(hs::gcd(12, 18), 6);
  CHECK_EQ(hs::gcd(-12, 18), 6);
  CHECK_EQ(hs::gcd(12, -18L), 6L);
  CHECK_EQ(hs::gcd(0, 5), 5);
  CHECK_EQ(hs::gcd(-5, 0), 5);
  CHECK_EQ(hs::gcd(0, 0), 0);
  CHECK_EQ(hs::gcd(17U, 13), 1U);
  CHECK_EQ(hs::gcd(1ULL << 63U, 1ULL << 40U), 1ULL << 40U);
  CHECK_EQ(hs::gcd(static_cast<signed char>(-128), 96), 32);
  static_assert(hs::is_same_v<decltype(hs::gcd(short{1}, 2L)), long>);
  static_assert(noexcept(hs::gcd(1, 2)));
  CHECK_EQ(hs::lcm(4, 6), 12);
  CHECK_EQ(hs::lcm(-4, 6L), 12L);
  CHECK_EQ(hs::lcm(0, 6), 0);
  CHECK_EQ(hs::lcm(7, 0), 0);
  CHECK_EQ(hs::lcm(1ULL << 40U, 3ULL << 20U), 3ULL << 40U);
}

namespace {
/// Compares with a search that tries every number. The second one isn't
/// negative.
constexpr void check_divisors(int a, int b) {
  const int size = a < 0 ? -a : a;
  int expected = size < b ? b : size;
  while (expected > 0 && (a % expected != 0 || b % expected != 0)) {
    --expected;
  }
  CHECK_EQ(hs::gcd(a, b), expected);
  CHECK_EQ(hs::gcd(b, a), expected);
  CHECK_EQ(hs::lcm(a, b), expected == 0 ? 0 : size / expected * b);
}
} // namespace

CONSTEXPR_TEST(numeric, finds_all_small_common_divisors) {
  for (int a = -12; a <= 12; ++a) {
    for (int b = 0; b <= 12; ++b) {
      check_divisors(a, b);
    }
  }
}

// At run time only, as gcd isn't constexpr in all versions of std.
TEST(numeric, finds_common_divisors_as_std_does) {
  unsigned long long a = 0x9e3779b97f4a7c15U;
  unsigned long long b = 0xbf58476d1ce4e5b9U;
  for (unsigned i = 0; i < 2000; ++i) {
    a = (a * 6364136223846793005U) + 1442695040888963407U;
    b = (b * 6364136223846793005U) + 1442695040888963407U;
    const auto x = (a >> (i % 60U)) * (i % 7U);
    const auto y = (b >> (i % 53U)) * (i % 14U);
    CHECK_EQ(hs::gcd(x, y), std::gcd(x, y));
    const auto small = static_cast<int>(x >> 33U);
    CHECK_EQ(hs::gcd(-small, static_cast<int>(y >> 40U)),
             std::gcd(-small, static_cast<int>(y >> 40U)));
  }
}

CONSTEXPR_TEST(numeric, finds_the_middle_of_numbers) {
  CHECK_EQ(hs::midpoint(1, 4), 2);
  CHECK_EQ(hs::midpoint(4, 1), 3);
  CHECK_EQ(hs::midpoint(-4, -1), -3);
  CHECK_EQ(hs::midpoint(-1, -4), -2);
  constexpr int least = std::numeric_limits<int>::min();
  constexpr int most = std::numeric_limits<int>::max();
  CHECK_EQ(hs::midpoint(least, most), -1);
  CHECK_EQ(hs::midpoint(most, least), 0);
  CHECK_EQ(hs::midpoint(most, most), most);
  CHECK_EQ(hs::midpoint(0xFFFFFFFFU, 0xFFFFFFFDU), 0xFFFFFFFEU);
  CHECK_EQ(hs::midpoint(static_cast<signed char>(-128),
                        static_cast<signed char>(127)),
           -1);
  static_assert(
      hs::is_same_v<decltype(hs::midpoint(short{1}, short{2})), short>);
}
CONSTEXPR_TEST(numeric, finds_the_middle_of_fractions) {
  using limits = std::numeric_limits<double>;
  CHECK(hs::midpoint(1.0, 2.0) == 1.5);
  CHECK(hs::midpoint(-1.0F, 1.0F) == 0.0F);
  CHECK(hs::midpoint(limits::max(), limits::max()) == limits::max());
  CHECK(hs::midpoint(limits::max(), -limits::max()) == 0);
  CHECK(hs::midpoint(limits::max(), 0.5) == limits::max() / 2);
  constexpr double tiny = limits::denorm_min();
  CHECK(hs::midpoint(tiny, tiny) == tiny);
  CHECK(hs::midpoint(3 * tiny, tiny) == 2 * tiny);
  CHECK(hs::midpoint(3.0L, 4.0L) == 3.5L);
}
CONSTEXPR_TEST(numeric, finds_the_middle_of_places) {
  const int row[5] = {};
  CHECK(hs::midpoint(row, row + 4) == row + 2);
  CHECK(hs::midpoint(row, row + 5) == row + 2);
  CHECK(hs::midpoint(row + 5, row) == row + 3);
  CHECK(hs::midpoint(row, row) == row);
}

namespace {
template <class T> constexpr T cut(int value) {
  constexpr int least = std::numeric_limits<T>::min();
  constexpr int most = std::numeric_limits<T>::max();
  return static_cast<T>(value < least ? least : value > most ? most : value);
}
/// Compares two numbers of one byte with the same in int.
template <class T> constexpr void check_pair(int a, int b) {
  const T x = static_cast<T>(a);
  const T y = static_cast<T>(b);
  CHECK_EQ(hs::saturating_add(x, y), cut<T>(a + b));
  CHECK_EQ(hs::saturating_sub(x, y), cut<T>(a - b));
  CHECK_EQ(hs::saturating_mul(x, y), cut<T>(a * b));
  if (b != 0) {
    CHECK_EQ(hs::saturating_div(x, y), cut<T>(a / b));
  }
}
template <class T> constexpr void check_ends(int step) {
  constexpr int least = std::numeric_limits<T>::min();
  constexpr int most = std::numeric_limits<T>::max();
  for (int a = least; a <= most; a += step) {
    for (int b = least; b <= most; b += step) {
      check_pair<T>(a, b);
    }
  }
}
} // namespace

CONSTEXPR_TEST(numeric, stops_at_the_end_of_a_type) {
  check_ends<signed char>(17);
  check_ends<unsigned char>(15);
  constexpr auto least = std::numeric_limits<long long>::min();
  constexpr auto most = std::numeric_limits<long long>::max();
  CHECK_EQ(hs::saturating_add(most, 1LL), most);
  CHECK_EQ(hs::saturating_add(least, -1LL), least);
  CHECK_EQ(hs::saturating_sub(least, 1LL), least);
  CHECK_EQ(hs::saturating_sub(0LL, least), most);
  CHECK_EQ(hs::saturating_mul(least, -1LL), most);
  CHECK_EQ(hs::saturating_mul(1LL << 40U, -(1LL << 40U)), least);
  CHECK_EQ(hs::saturating_div(least, -1LL), most);
  CHECK_EQ(hs::saturating_mul(1U << 31U, 2U), 0xFFFFFFFFU);
}
TEST(numeric, stops_at_the_end_for_all_bytes) { // Too many for a constant.
  check_ends<signed char>(1);
  check_ends<unsigned char>(1);
}
CONSTEXPR_TEST(numeric, casts_to_the_nearest_number) {
  CHECK_EQ(hs::saturating_cast<unsigned char>(300), 255);
  CHECK_EQ(hs::saturating_cast<unsigned char>(-3), 0);
  CHECK_EQ(hs::saturating_cast<unsigned char>(200), 200);
  CHECK_EQ(hs::saturating_cast<signed char>(200U), 127);
  CHECK_EQ(hs::saturating_cast<signed char>(-200), -128);
  CHECK_EQ(hs::saturating_cast<int>(0xFFFFFFFFU), 0x7FFFFFFF);
  CHECK_EQ(hs::saturating_cast<unsigned>(-1), 0U);
  CHECK_EQ(hs::saturating_cast<unsigned long long>(-1), 0ULL);
  CHECK_EQ(hs::saturating_cast<int>(-(1LL << 40U)),
           std::numeric_limits<int>::min());
  CHECK_EQ(hs::saturating_cast<long long>(5), 5LL);
}

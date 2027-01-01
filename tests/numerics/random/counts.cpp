#include "check.hpp"

#include <headstart/cmath.hpp>
#include <headstart/random.hpp>

namespace hs = headstart;

namespace {

/// Whether the last few digits differ at most. `spread` is how far the counts
/// usually are from their mean, and so large numbers are subtracted.
constexpr bool is_near(double number, double expected, double spread) {
  const double off = number < expected ? expected - number : number - expected;
  return off < 1e-10 + (2e-15 * spread);
}

/// The logarithm of the chance of k events.
struct event_row {
  double k;
  double mean;
  double logarithm;
};
/// The same for k successes, beside that of the likeliest count.
struct success_row {
  double k;
  double tries;
  double chance;
  double likeliest;
  double logarithm;
};

} // namespace

// The logarithms are from mpmath, which had 60 digits of them.
CONSTEXPR_TEST(random, chances_of_events) {
  constexpr event_row rows[] = {
      {0, 12, -12},
      {9, 10, -2.0785616431350586},
      {10, 10, -2.0785616431350586},
      {25, 12.5, -7.360389115274134},
      {1000, 1050.5, -5.606658203108242},
      {1000050000, 1e9, -12.530575618323713},
      {999999940000000, 1e15, -19.988326736660017},
      {0x1p31 + 1e18, 1e18, -23.948047378787933},
  };
  for (const event_row &row : rows) {
    CHECK(is_near(hs::detail::log_of_events(row.k, row.mean), row.logarithm,
                  hs::detail::find_sqrt(row.mean)));
  }
}
CONSTEXPR_TEST(random, chances_of_successes) {
  constexpr success_row rows[] = {
      {0, 30, 0.4, 12, -13.409995347837253},
      {30, 30, 0.5, 15, -18.85969358114838},
      {9, 100, 0.125, 12, -0.4761880838328985},
      {40, 100, 0.125, 12, -24.282889236168952},
      {500050000, 1e9, 0.5, 500000000, -5.000000003333334},
      {299999970000000, 1e15, 0.3, 300000000000000, -2.1428571535160077},
      {2.5e17 - 0x1p29, 1e18, 0.25, 2.5e17, -0.7686143360555339},
  };
  for (const success_row &row : rows) {
    const double logarithm =
        hs::detail::log_of_successes(row.k, row.tries, row.chance) -
        hs::detail::log_of_successes(row.likeliest, row.tries, row.chance);
    CHECK(is_near(logarithm, row.logarithm,
                  hs::detail::find_sqrt(row.tries * row.chance)));
  }
}

// 5!, 9! and 10!, with which the table ends. For 5 the formula alone would be
// off by 2 / 10^9.
CONSTEXPR_TEST(random, logarithm_of_a_factorial) {
  struct known {
    double k;
    double factorial;
  };
  const known rows[] = {{5, 120}, {9, 362880}, {10, 3628800}};
  for (const known &row : rows) {
    const double k = row.k;
    const double number = 0.91893853320467274 + ((k + 0.5) * hs::log(k + 1)) -
                          (k + 1) + hs::detail::stirling_rest(k);
    CHECK(is_near(number, hs::log(row.factorial), 1));
  }
}
CONSTEXPR_TEST(random, logarithm_of_what_is_left_of_1) {
  CHECK_EQ(hs::detail::log_of_rest(0.0), 0.0);
  CHECK_EQ(hs::detail::log_of_rest(0x1p-60), -0x1p-60);
  CHECK_EQ(hs::detail::log_of_rest(0x1p-53), -0x1p-53);
  CHECK_EQ(hs::detail::log_of_rest(0.5), -0.6931471805599453);
  CHECK_EQ(hs::detail::log_of_rest(-1.0), 0.6931471805599453);
}

// Their type ends before the number does.
CONSTEXPR_TEST(random, counts_that_are_too_large) {
  CHECK_EQ(hs::detail::to_whole<signed char>(126.9), 126);
  CHECK_EQ(hs::detail::to_whole<signed char>(127.0), 127);
  CHECK_EQ(hs::detail::to_whole<signed char>(1e300), 127);
  CHECK_EQ(hs::detail::to_whole<long long>(0x1p63), 0x7fffffffffffffff);
  CHECK_EQ(hs::detail::to_whole<unsigned long long>(0x1p64), ~0ULL);
  hs::mt19937 random;
  CHECK_EQ(hs::geometric_distribution<short>(1e-18)(random), 0x7fff);
  CHECK_EQ(hs::poisson_distribution<unsigned char>(1e6)(random), 255);
}
CONSTEXPR_TEST(random, counts_that_are_certain) {
  hs::mt19937 random;
  CHECK_EQ(hs::binomial_distribution(7, 0.0)(random), 0);
  CHECK_EQ(hs::binomial_distribution(7, 1.0)(random), 7);
  CHECK_EQ(hs::binomial_distribution(0, 0.5)(random), 0);
  CHECK_EQ(hs::negative_binomial_distribution(7, 1.0)(random), 0);
  CHECK(!hs::bernoulli_distribution(0)(random));
  CHECK(hs::bernoulli_distribution(1)(random));
}

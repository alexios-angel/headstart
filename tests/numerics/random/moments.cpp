#include "check.hpp"

#include <headstart/random.hpp>

// The mean and the variance of many numbers. That takes too long for a
// constant, and the numbers are the same there.

namespace hs = headstart;

namespace {

/// Whether 200,000 numbers have the mean and the variance that they should
/// have. Both may be off by 5 times what is usual for so many numbers.
template <class D>
void check_moments(D distribution, double mean, double variance) {
  constexpr int count = 200000;
  hs::mt19937_64 random(2026);
  double sum = 0;
  double squares = 0;
  double fourths = 0;
  for (int i = 0; i < count; ++i) {
    const double off = static_cast<double>(distribution(random)) - mean;
    sum += off;
    squares += off * off;
    fourths += off * off * off * off;
  }
  CHECK(sum * sum / count < 25 * variance);
  const double middle = squares / count;
  const double spread = (fourths / count) - (middle * middle);
  const double off = middle - variance;
  CHECK(off * off * count <= 25 * spread + 1e-6 * variance * variance);
}

} // namespace

TEST(random, moments_of_uniform_distributions) {
  check_moments(hs::uniform_int_distribution(-10, 10), 0, 440.0 / 12);
  check_moments(hs::uniform_int_distribution<long long>(0, 3000000000), 1.5e9,
                0.75e18);
  check_moments(hs::uniform_real_distribution(2.0, 5.0), 3.5, 0.75);
}
TEST(random, moments_of_normal_distributions) {
  check_moments(hs::normal_distribution(3.0, 2.0), 3, 4);
  check_moments(hs::normal_distribution(3.0F, 2.0F), 3, 4);
  // e^(m + s^2 / 2), and its square times e^(s^2) - 1.
  check_moments(hs::lognormal_distribution(1.0, 0.25), 2.804569356237227,
                0.507288214182373);
}
TEST(random, moments_of_quotients) {
  check_moments(hs::chi_squared_distribution(5.0), 5, 10);
  check_moments(hs::chi_squared_distribution(1.0F), 1, 2);
  check_moments(hs::fisher_f_distribution(8.0, 30.0), 30.0 / 28,
                2.0 * 900 * 36 / (8.0 * 784 * 26));
  check_moments(hs::student_t_distribution(20.0), 0, 20.0 / 18);
}
TEST(random, moments_of_waiting_distributions) {
  check_moments(hs::exponential_distribution(4.0), 0.25, 0.0625);
  check_moments(hs::gamma_distribution(7.5, 2.0), 15, 30);
  check_moments(hs::gamma_distribution(1.0, 2.0), 2, 4);
  check_moments(hs::gamma_distribution(0.5, 2.0), 1, 2);
  check_moments(hs::weibull_distribution(2.0, 3.0), 2.6586807763582737,
                1.931416529422965);
  check_moments(hs::extreme_value_distribution(1.0, 2.0), 2.1544313298030655,
                6.579736267392906);
}
TEST(random, moments_of_counting_distributions) {
  check_moments(hs::bernoulli_distribution(0.3), 0.3, 0.21);
  check_moments(hs::geometric_distribution(0.2), 4, 20);
  check_moments(hs::negative_binomial_distribution(6, 0.4), 9, 22.5);
}
// Few events, the fewest that are guessed, and many.
TEST(random, moments_of_poisson_distributions) {
  for (const double mean : {0.5, 4.0, 9.99, 10.0, 100.0, 1e6, 1e15, 1e18}) {
    check_moments(hs::poisson_distribution<long long>(mean), mean, mean);
  }
}
TEST(random, moments_of_binomial_distributions) {
  for (const double p : {0.001, 0.1, 0.4999, 0.5, 0.75, 0.999}) {
    for (const long long tries : {1LL, 30LL, 5000LL, 1000000000000000000LL}) {
      const double mean = static_cast<double>(tries) * p;
      check_moments(hs::binomial_distribution<long long>(tries, p), mean,
                    mean * (1 - p));
    }
  }
}
TEST(random, moments_of_weighted_distributions) {
  check_moments(hs::discrete_distribution({1, 2, 3, 4}), 2, 1);
  check_moments(hs::piecewise_constant_distribution<double>(
                    {0, 1, 3}, [](double) { return 1; }),
                1.25, 37.0 / 48);
  check_moments(hs::piecewise_linear_distribution<double>(
                    {0, 1}, [](double x) { return x; }),
                2.0 / 3, 1.0 / 18);
}

// It has no mean. A half of the numbers is below a(), and a quarter each more
// than b() away.
TEST(random, quarters_of_a_cauchy_distribution) {
  hs::mt19937_64 random(2026);
  hs::cauchy_distribution distribution(1.0, 3.0);
  int quarters[4]{};
  for (int i = 0; i < 100000; ++i) {
    const double x = distribution(random);
    ++quarters[x < -2 ? 0 : x < 1 ? 1 : x < 4 ? 2 : 3];
  }
  for (const int count : quarters) {
    CHECK(count > 24300 && count < 25700);
  }
}

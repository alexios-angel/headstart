#include "check.hpp"

#include <headstart/random.hpp>

#include <cmath>
#include <random>

namespace hs = headstart;

// The standard doesn't say which numbers a distribution gives. These ones have
// those of libstdc++, exactly or but for the last digits. They only run,
// because the distributions of std don't work in a constant.
#if defined(_GLIBCXX_RELEASE) && _GLIBCXX_RELEASE >= 11

namespace {

template <class Engine, class StdEngine, class Ours, class Std>
int count_different(Ours ours, Std theirs, double tolerance) {
  Engine random(2026);
  StdEngine std_random(2026);
  int different = 0;
  for (int i = 0; i < 2000; ++i) {
    const auto number = ours(random);
    const auto expected = theirs(std_random);
    const double off =
        std::fabs(static_cast<double>(number) - static_cast<double>(expected));
    const double limit =
        tolerance * (1 + std::fabs(static_cast<double>(expected)));
    different += number == expected || off < limit ? 0 : 1;
  }
  // Both have taken as many numbers.
  return random() == std_random() ? different : 2000;
}
/// With generators of 32 and of 64 random bits, and one of other numbers. For
/// 64 bits libstdc++ goes another way where it has no __int128.
template <class Ours, class Std> void compare_whole(Ours ours, Std theirs) {
  CHECK_EQ((count_different<hs::mt19937, std::mt19937>(ours, theirs, 0)), 0);
#ifdef __SIZEOF_INT128__
  CHECK_EQ((count_different<hs::mt19937_64, std::mt19937_64>(ours, theirs, 0)),
           0);
#endif
  CHECK_EQ(
      (count_different<hs::minstd_rand, std::minstd_rand>(ours, theirs, 0)), 0);
}
/// The same for distributions that begin with generate_canonical(). GCC has the
/// rule of C++26 since version 16, but takes the bits that this drops, too.
/// Before that a generator without random bits gave other numbers.
template <class Ours, class Std>
void compare(Ours ours, Std theirs, double tolerance = 0) {
  CHECK_EQ(
      (count_different<hs::mt19937, std::mt19937>(ours, theirs, tolerance)), 0);
  CHECK_EQ((count_different<hs::mt19937_64, std::mt19937_64>(ours, theirs,
                                                             tolerance)),
           0);
#if _GLIBCXX_RELEASE >= 16
  CHECK_EQ((count_different<hs::minstd_rand, std::minstd_rand>(ours, theirs,
                                                               tolerance)),
           0);
#endif
}

/// Far more than some last digits, and far less than a chance could do.
constexpr double nearly = 1e-11;

} // namespace

TEST(random, uniform_int_has_the_numbers_of_libstdcxx) {
  compare_whole(hs::uniform_int_distribution(0, 99),
                std::uniform_int_distribution<int>(0, 99));
  compare_whole(
      hs::uniform_int_distribution(-2147483647 - 1, 2147483647),
      std::uniform_int_distribution<int>(-2147483647 - 1, 2147483647));
  compare_whole(hs::uniform_int_distribution(0U, 3000000000U),
                std::uniform_int_distribution<unsigned>(0U, 3000000000U));
  compare_whole(hs::uniform_int_distribution<short>(-7, 1000),
                std::uniform_int_distribution<short>(-7, 1000));
  compare_whole(
      hs::uniform_int_distribution(0LL, 1000000000000000000LL),
      std::uniform_int_distribution<long long>(0LL, 1000000000000000000LL));
  compare_whole(hs::uniform_int_distribution(0ULL, ~0ULL),
                std::uniform_int_distribution<unsigned long long>(0ULL, ~0ULL));
}

TEST(random, uniform_real_is_near_that_of_libstdcxx) {
  compare(hs::uniform_real_distribution(0.0, 1.0),
          std::uniform_real_distribution<double>(0.0, 1.0), nearly);
  compare(hs::uniform_real_distribution(-3.0, 8.0),
          std::uniform_real_distribution<double>(-3.0, 8.0), nearly);
  compare(hs::bernoulli_distribution(0.3), std::bernoulli_distribution(0.3));
}

TEST(random, waiting_times_are_near_those_of_libstdcxx) {
  compare(hs::exponential_distribution(1.5),
          std::exponential_distribution<double>(1.5), nearly);
  compare(hs::weibull_distribution(1.5, 2.0),
          std::weibull_distribution<double>(1.5, 2.0), nearly);
  compare(hs::extreme_value_distribution(1.0, 2.0),
          std::extreme_value_distribution<double>(1.0, 2.0), nearly);
  compare(hs::gamma_distribution(2.5, 2.0),
          std::gamma_distribution<double>(2.5, 2.0), nearly);
  compare(hs::gamma_distribution(0.5, 2.0),
          std::gamma_distribution<double>(0.5, 2.0), nearly);
  compare(hs::geometric_distribution(0.1),
          std::geometric_distribution<int>(0.1));
}

TEST(random, normal_numbers_are_near_those_of_libstdcxx) {
  compare(hs::normal_distribution(5.0, 2.0),
          std::normal_distribution<double>(5.0, 2.0), nearly);
  compare(hs::lognormal_distribution(1.0, 0.5),
          std::lognormal_distribution<double>(1.0, 0.5), nearly);
  compare(hs::chi_squared_distribution(3.0),
          std::chi_squared_distribution<double>(3.0), nearly);
  compare(hs::fisher_f_distribution(4.0, 6.0),
          std::fisher_f_distribution<double>(4.0, 6.0), nearly);
  compare(hs::student_t_distribution(5.0),
          std::student_t_distribution<double>(5.0), nearly);
}

TEST(random, weighted_numbers_are_near_those_of_libstdcxx) {
  const double weights[] = {1, 0, 2.5, 4, 0.25};
  const double points[] = {-1, 0, 2, 3, 7};
  compare(hs::discrete_distribution<int>(weights + 0, weights + 5),
          std::discrete_distribution<int>(weights + 0, weights + 5));
  compare(hs::piecewise_constant_distribution<double>(points + 0, points + 5,
                                                      weights + 1),
          std::piecewise_constant_distribution<double>(points + 0, points + 5,
                                                       weights + 1),
          nearly);
  compare(hs::piecewise_linear_distribution<double>(points + 0, points + 5,
                                                    weights + 0),
          std::piecewise_linear_distribution<double>(points + 0, points + 5,
                                                     weights + 0),
          nearly);
}

#endif

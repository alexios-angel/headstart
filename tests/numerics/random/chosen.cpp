#include "check.hpp"
#include "listed.hpp"

#include <headstart/random.hpp>

namespace hs = headstart;

namespace {

/// Whether a distribution makes `expected` of some parts of 1, and takes all of
/// them.
template <class D, hs::size_t Count>
constexpr bool makes(D distribution, const double (&parts)[Count],
                     typename D::result_type expected) {
  listed_parts random{parts};
  return is_promised(distribution(random), expected) &&
         random.next == parts + Count;
}

} // namespace

// Each of them would be infinite, or nearly so.
CONSTEXPR_TEST(random, parts_that_a_formula_cannot_take) {
  CHECK(makes(hs::extreme_value_distribution(1.0, 2.0), {0, 0.5},
              0x1.bba794deeb5d0p+0));
  CHECK(makes(hs::cauchy_distribution(0.0, 1.0), {0.5, 0.25},
              0x1.fffffffffffffp-1));
  CHECK(makes(hs::gamma_distribution(0.5, 1.0), {0.5, 0.35, 0.001, 0, 0.25},
              0x1.4157d7fd953b9p-9));
  CHECK(makes(hs::exponential_distribution(1.0), {0}, 0));
}

// The point (-1, -1) is outside, and (0, 0) has no direction.
CONSTEXPR_TEST(random, points_that_are_not_in_the_circle) {
  CHECK(makes(hs::normal_distribution(), {0, 0, 0.5, 0.25},
              -0x1.aa4499161cd47p+0));
  CHECK(makes(hs::normal_distribution(), {0.5, 0.5, 0.5, 0.25},
              -0x1.aa4499161cd47p+0));
}
// The first normal number is -2.19. The quick test takes shares up to 0.2323
// there, and the logarithm up to 0.2343. The next normal number is 0.
CONSTEXPR_TEST(random, gamma_numbers_that_are_left_out) {
  CHECK(makes(hs::gamma_distribution(), {0.5, 0.35, 0.2322},
              0x1.8a3ab5b245cb9p-11));
  CHECK(makes(hs::gamma_distribution(), {0.5, 0.35, 0.2342},
              0x1.8a3ab5b245cb9p-11));
  CHECK(makes(hs::gamma_distribution(), {0.5, 0.35, 0.2344, 0.5},
              0x1.5555555555556p-1));
}

// The guess is right in the middle, and its chance decides how high the second
// part may be.
CONSTEXPR_TEST(random, guesses_that_are_left_out) {
  CHECK(makes(hs::poisson_distribution(100.0), {0.5, 0.97}, 100));
  CHECK(makes(hs::poisson_distribution(100.0), {0.5, 0.975, 0.5, 0.1}, 100));
  CHECK(makes(hs::binomial_distribution(100, 0.5), {0.5, 0.925}, 50));
  CHECK(makes(hs::binomial_distribution(100, 0.5), {0.5, 0.93, 0.5, 0.1}, 50));
}
// These would be negative, or more than there are.
CONSTEXPR_TEST(random, guesses_that_cannot_be) {
  CHECK(makes(hs::poisson_distribution(12.0), {0.001, 0.0001, 0.5, 0.1}, 12));
  CHECK(makes(hs::binomial_distribution(30, 0.5), {0.005, 0.5, 0.5, 0.1}, 15));
  CHECK(makes(hs::binomial_distribution(30, 0.5), {0.995, 0.5, 0.5, 0.1}, 15));
}

CONSTEXPR_TEST(random, parts_between_two_counts) {
  CHECK(makes(hs::binomial_distribution(1, 0.5), {0.5 - 0x1p-53}, 0));
  CHECK(makes(hs::binomial_distribution(1, 0.5), {0.5}, 1));
  CHECK(makes(hs::poisson_distribution(1e-300), {1 - 0x1p-53}, 0));
  CHECK(makes(hs::bernoulli_distribution(0.5), {0.5 - 0x1p-53}, true));
  CHECK(makes(hs::bernoulli_distribution(0.5), {0.5}, false));
}

// What it has kept only matters as long as it is the next number.
CONSTEXPR_TEST(random, normal_distributions_with_the_same_future) {
  const double right[] = {0.75, 0.5};
  const double left[] = {0.25, 0.5};
  hs::normal_distribution<> one;
  hs::normal_distribution<> other;
  listed_parts random{right};
  CHECK_EQ(one(random), 0.0);
  CHECK(one != other);
  random.next = left;
  CHECK_EQ(other(random), 0.0);
  CHECK(one != other);
  // Both give what they have kept, and forget it.
  CHECK_EQ(one(random), -other(random));
  CHECK(one == other);
}

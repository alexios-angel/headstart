#include "check.hpp"
#include "listed.hpp"

#include <headstart/random.hpp>
#include <headstart/vector.hpp>

#include <sstream>

namespace hs = headstart;

namespace {

constexpr double twice(double x) { return 2 * x; }

} // namespace

CONSTEXPR_20_TEST(random, probabilities) {
  const hs::discrete_distribution distribution({10, 30, 0, 40});
  CHECK(distribution.probabilities() == hs::vector<double>{.125, .375, 0, .5});
  CHECK((distribution.min)() == 0 && (distribution.max)() == 3);
  const float weights[] = {3, 1};
  const hs::discrete_distribution<short> other(weights, weights + 2);
  CHECK(other.probabilities() == hs::vector<double>{.75, .25});
  CHECK(other.param().probabilities() == hs::vector<double>{.75, .25});
  const hs::discrete_distribution<> plain;
  CHECK(plain.probabilities() == hs::vector<double>{1});
  CHECK_EQ((plain.max)(), 0);
}
// The function gets the middle of each part: 0.5, 1.5, 2.5 and 3.5.
CONSTEXPR_20_TEST(random, probabilities_from_a_function) {
  const hs::discrete_distribution<> distribution(4, 0, 4, twice);
  CHECK(distribution.probabilities() ==
        hs::vector<double>{.0625, .1875, .3125, .4375});
  const hs::discrete_distribution<> none(0, 0, 4, twice);
  CHECK(none.probabilities() == hs::vector<double>{1});
}
CONSTEXPR_20_TEST(random, discrete_numbers) {
  const double parts[] = {0, .125, .25, .4999, .5, .75, 1 - 0x1p-53};
  listed_parts random{parts};
  hs::discrete_distribution<> distribution({0, 1, 0, 3, 0, 4, 0, 0});
  for (const int number : {1, 3, 3, 3, 5, 5, 5}) {
    CHECK_EQ(distribution(random), number);
  }
  // There is nothing to choose, so no number is lost.
  random.next = parts;
  distribution.param(hs::discrete_distribution<>::param_type({7}));
  CHECK_EQ(distribution(random), 0);
  CHECK_EQ(random.next, parts);
}
// Each part is 0.1, and the sum of ten is rounded to less than 1.
CONSTEXPR_20_TEST(random, last_number_before_one_without_a_chance) {
  const double parts[] = {1 - 0x1p-53};
  listed_parts random{parts};
  hs::discrete_distribution<> distribution({1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0});
  CHECK_EQ(distribution(random), 9);
}

CONSTEXPR_20_TEST(random, intervals_and_densities) {
  const double points[] = {10, 14, 16, 17};
  const double weights[] = {25, 62.5, 12.5};
  const hs::piecewise_constant_distribution<> steps(points, points + 4,
                                                    weights);
  CHECK(steps.intervals() == hs::vector<double>{10, 14, 16, 17});
  CHECK(steps.densities() == hs::vector<double>{.0625, .3125, .125});
  CHECK((steps.min)() == 10 && (steps.max)() == 17);
  // The areas are 5, 3 and 2.
  const double heights[] = {1, 1.5, 1.5, 2.5};
  const hs::piecewise_linear_distribution<> lines(points, points + 4, heights);
  CHECK(lines.intervals() == hs::vector<double>{10, 14, 16, 17});
  CHECK(lines.densities() == hs::vector<double>{.1, .15, .15, .25});
  CHECK((lines.min)() == 10 && (lines.max)() == 17);
}
CONSTEXPR_20_TEST(random, densities_from_a_function) {
  const hs::piecewise_constant_distribution<float> steps({0, 2, 6}, twice);
  CHECK(steps.densities() == hs::vector<float>{.1F, .2F});
  const hs::piecewise_constant_distribution<> even(2, 0, 4, twice);
  CHECK(even.intervals() == hs::vector<double>{0, 2, 4});
  CHECK(even.densities() == hs::vector<double>{.125, .375});
  const hs::piecewise_linear_distribution<> line({0, 1, 2}, twice);
  CHECK(line.densities() == hs::vector<double>{0, .5, 1});
  const hs::piecewise_linear_distribution<float> same(2, 0, 2, twice);
  CHECK(same.intervals() == hs::vector<float>{0, 1, 2});
  CHECK(same.densities() == hs::vector<float>{0, .5F, 1});
}
CONSTEXPR_20_TEST(random, piecewise_distributions_without_points) {
  const double points[] = {5};
  const hs::piecewise_constant_distribution<> steps(points, points + 1, points);
  CHECK(steps == hs::piecewise_constant_distribution<>());
  CHECK(steps.intervals() == hs::vector<double>{0, 1});
  CHECK(steps.densities() == hs::vector<double>{1});
  const hs::piecewise_linear_distribution<> lines({5}, twice);
  CHECK(lines == hs::piecewise_linear_distribution<>());
  CHECK(lines.intervals() == hs::vector<double>{0, 1});
  CHECK(lines.densities() == hs::vector<double>{1, 1});
}

CONSTEXPR_20_TEST(random, numbers_from_steps) {
  const double parts[] = {0, .125, .25, .5, .875, .9375, 1 - 0x1p-53};
  listed_parts random{parts};
  const float points[] = {10, 14, 16, 17};
  const double weights[] = {25, 62.5, 12.5};
  hs::piecewise_constant_distribution<float> steps(points, points + 4, weights);
  for (const float number : {10.0F, 12.0F, 14.0F, 14.8F, 16.0F, 16.5F}) {
    CHECK_EQ(steps(random), number);
  }
  // The nearest float to the last one is 17.
  CHECK_EQ(steps(random), 17 - 0x1p-19F);
}
// The first line goes from 0 to 1 / 2, and the second one down to 0 again.
CONSTEXPR_20_TEST(random, numbers_from_lines) {
  const double parts[] = {0, .125, .5, .875, 1 - 0x1p-53};
  listed_parts random{parts};
  const double points[] = {0, 2, 4};
  const double heights[] = {0, 1, 0};
  hs::piecewise_linear_distribution<> lines(points, points + 3, heights);
  for (const double number : {0.0, 1.0, 2.0, 3.0}) {
    CHECK_EQ(lines(random), number);
  }
  CHECK(lines(random) < 4);
}

// The standard forbids weights that add up to 0. But then no number is behind
// the last one. This only runs, because 0 / 0 is no constant.
TEST(random, weights_of_0) {
  hs::minstd_rand random;
  hs::discrete_distribution<> discrete({0, 0, 0});
  hs::piecewise_constant_distribution<> steps({1, 2, 3},
                                              [](double) { return 0; });
  hs::piecewise_linear_distribution<> lines({1, 2, 3},
                                            [](double) { return 0; });
  for (int i = 0; i < 100; ++i) {
    CHECK(discrete(random) <= discrete.max());
    const double step = steps(random);
    CHECK(1 <= step && step <= 3);
    const double line = lines(random);
    CHECK(1 <= line && line <= 3);
  }
}

// A std stream isn't constexpr.
TEST(random, text_of_weights) {
  std::stringstream stream;
  const hs::discrete_distribution<> discrete({1, 2, 4});
  const hs::piecewise_constant_distribution<> steps({0, .3, 7}, twice);
  const hs::piecewise_linear_distribution<float> lines({0, .3F, 7}, twice);
  stream << discrete << ' ' << steps << ' ' << lines << " 0 5 ";
  hs::discrete_distribution<> discrete_2;
  hs::piecewise_constant_distribution<> steps_2;
  hs::piecewise_linear_distribution<float> lines_2;
  stream >> discrete_2 >> steps_2 >> lines_2;
  CHECK(!stream.fail());
  CHECK(discrete == discrete_2 && steps == steps_2 && lines == lines_2);
  // A list without numbers makes a new distribution, and one that ends too
  // early changes nothing.
  stream >> discrete_2;
  CHECK(!stream.fail() && discrete_2 == hs::discrete_distribution<>());
  stream >> steps_2;
  CHECK(stream.fail() && steps == steps_2);
}

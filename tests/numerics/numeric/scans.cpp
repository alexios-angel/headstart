// partial_sum, adjacent_difference, the scans and iota.
#include "algorithms/kinds.hpp"

#include <headstart/numeric.hpp>

namespace hs = headstart;
using kinds::level;
using kinds::place;

namespace {
constexpr auto behind = [](int a, int b) { return (a * 10) + b; };
constexpr auto twice = [](int x) { return 2 * x; };
} // namespace

CONSTEXPR_TEST(numeric, sums_up_step_by_step) {
  kinds::each<level::input>([](auto it) {
    int row[] = {1, 2, 3, 4};
    int made[5] = {};
    CHECK(place(hs::partial_sum(it(row + 0), it(row + 4), it(made + 0))) ==
          made + 4);
    CHECK(kinds::holds(made, {1, 3, 6, 10, 0}));
    CHECK(place(hs::partial_sum(it(row + 0), it(row + 3), it(made + 0),
                                behind)) == made + 3);
    CHECK(kinds::holds(made, {1, 12, 123, 10, 0}));
    CHECK(place(hs::partial_sum(it(row + 0), it(row + 0), it(made + 4))) ==
          made + 4);
    // The place for the sums may be the range itself.
    CHECK(place(hs::partial_sum(it(row + 0), it(row + 4), it(row + 0))) ==
          row + 4);
    CHECK(kinds::holds(row, {1, 3, 6, 10}));
    CHECK(place(hs::adjacent_difference(it(row + 0), it(row + 4),
                                        it(row + 0))) == row + 4);
    CHECK(kinds::holds(row, {1, 2, 3, 4}));
    CHECK(place(hs::adjacent_difference(it(row + 0), it(row + 3), it(made + 1),
                                        behind)) == made + 4);
    CHECK(kinds::holds(made, {1, 1, 21, 32, 0}));
    CHECK(place(hs::adjacent_difference(it(row + 1), it(row + 1),
                                        it(made + 0))) == made);
  });
}
CONSTEXPR_TEST(numeric, scans_without_the_last_one) {
  kinds::each<level::input>([](auto it) {
    int row[] = {1, 2, 3, 4};
    long made[5] = {};
    const auto from = it(row + 0);
    const auto to = it(row + 4);
    CHECK(place(hs::exclusive_scan(from, to, it(made + 0), 10L)) == made + 4);
    CHECK(kinds::holds(made, {10, 11, 13, 16, 0}));
    CHECK(place(hs::exclusive_scan(from, to, it(made + 0), 9, behind)) ==
          made + 4);
    CHECK(kinds::holds(made, {9, 91, 912, 9123, 0}));
    CHECK(place(hs::transform_exclusive_scan(from, to, it(row + 0), 7, behind,
                                             twice)) == row + 4);
    CHECK(kinds::holds(row, {7, 72, 724, 7246}));
    CHECK(place(hs::exclusive_scan(from, from, it(made + 1), 5)) == made + 1);
  });
}
CONSTEXPR_TEST(numeric, scans_with_the_last_one) {
  kinds::each<level::input>([](auto it) {
    int row[] = {1, 2, 3, 4};
    long made[5] = {};
    const auto from = it(row + 0);
    const auto to = it(row + 4);
    CHECK(place(hs::inclusive_scan(from, to, it(made + 0))) == made + 4);
    CHECK(kinds::holds(made, {1, 3, 6, 10, 0}));
    CHECK(place(hs::inclusive_scan(from, to, it(made + 0), behind)) ==
          made + 4);
    CHECK(kinds::holds(made, {1, 12, 123, 1234, 0}));
    CHECK(place(hs::inclusive_scan(from, to, it(made + 0), behind, 9)) ==
          made + 4);
    CHECK(kinds::holds(made, {91, 912, 9123, 91234, 0}));
    CHECK(place(hs::transform_inclusive_scan(from, to, it(made + 0), behind,
                                             twice, 1)) == made + 4);
    CHECK(kinds::holds(made, {12, 124, 1246, 12468, 0}));
    CHECK(place(hs::transform_inclusive_scan(from, to, it(row + 0), behind,
                                             twice)) == row + 4);
    CHECK(kinds::holds(row, {2, 24, 246, 2468}));
    CHECK(place(hs::inclusive_scan(from, from, it(made + 1))) == made + 1);
    CHECK(place(hs::transform_inclusive_scan(from, from, it(made + 1), behind,
                                             twice)) == made + 1);
  });
}
CONSTEXPR_TEST(numeric, counts_up) {
  kinds::each<level::forward>([](auto it) {
    long row[5] = {};
    hs::iota(it(row + 1), it(row + 4), 7);
    CHECK(kinds::holds(row, {0, 7, 8, 9, 0}));
    hs::iota(it(row + 0), it(row + 0), 7);
    CHECK_EQ(row[0], 0);
    const char *places[3] = {};
    const char text[] = "ab";
    hs::iota(it(places + 0), it(places + 3), text + 0);
    CHECK(places[0] == text && places[2] == text + 2);
  });
}

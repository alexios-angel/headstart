#include "../flats.hpp"

CONSTEXPR_20_TEST(flat_set, changes_as_the_second_of_an_array) {
  with_each_flat([](const auto &none) { changes_as_the_second(none); });
}
// What only a sorted one has, and what only a map has.
CONSTEXPR_20_TEST(flat_map, changes_as_the_second_of_an_array) {
  using map = headstart::flat_map<int, int>;
  map both[2]{{{1, 10}}, {{2, 20}, {3, 30}}};
  map &one = both[1];
  one[4] = 40;
  one.try_emplace(5, 50);
  one.insert_or_assign(2, 21);
  CHECK_EQ(one.at(2) + one[5], 71);
  CHECK(one.lower_bound(3) != one.upper_bound(3));
  CHECK_EQ(one.rbegin()->first, 5);
  CHECK(both[0] < one);
  one.replace({1, 2}, {5, 6});
  CHECK_EQ(one.values()[1], 6);
  CHECK_EQ(static_cast<map &&>(one).extract().keys.size(), 2U);
  CHECK(one.empty());
}

#include "../tables.hpp"

CONSTEXPR_20_TEST(unordered_map, changes_as_the_second_of_an_array) {
  with_each_table([](const auto &none) { changes_as_the_second(none); });
}
// What only a map has, and what only a table has.
CONSTEXPR_20_TEST(unordered_map, finds_as_the_second_of_an_array) {
  using map = headstart::unordered_map<int, int>;
  map both[2]{{{1, 10}}, {{2, 20}, {3, 30}}};
  map &one = both[1];
  one[4] = 40;
  one.try_emplace(5, 50);
  one.insert_or_assign(2, 21);
  CHECK_EQ(one.at(2) + one[5], 71);
  one.rehash(100);
  CHECK(one.bucket_count() >= 100U);
  CHECK(one.cbegin(one.bucket(3)) != one.cend(one.bucket(3)));
  one.insert(both[0].extract(1));
  CHECK(both[0].empty());
  both[0].merge(one);
  CHECK(one.empty());
  CHECK_EQ(digits(both[0]), 12345);
  CHECK(one.get_allocator() == both[0].get_allocator());
}

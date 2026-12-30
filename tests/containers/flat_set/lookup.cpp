// The functions of flat containers that look for a key.
#include "../flats.hpp"

namespace hs = headstart;

CONSTEXPR_20_TEST(flat_set, finds_a_key) {
  with_each_flat([](const auto &none) { finds_each_key(none, 5); });
  finds_each_key(hs::flat_multiset<int, by_value>(), 5);
  finds_each_key(hs::flat_set<int, hs::less<>>(), 5);
}
TEST(flat_set, finds_a_key_in_any_order) {
  with_each_flat([](const auto &none) { finds_each_key(none); });
  finds_each_key(hs::flat_set<int, by_value>());
  finds_each_key(hs::flat_set<int, hs::greater<int>>());
  finds_each_key(hs::flat_multiset<int, hs::greater<>>());
  finds_each_key(hs::flat_map<int, int, by_value>());
  finds_each_key(hs::flat_multimap<int, int, hs::greater<>>());
}
// The other form of each function, for a set that isn't const.
CONSTEXPR_20_TEST(flat_set, finds_a_place_to_erase) {
  hs::flat_multiset<int> all{1, 2, 2, 3, 4};
  CHECK_EQ(*all.erase(all.find(2)), 2);
  CHECK_EQ(*all.erase(all.lower_bound(2)), 3);
  CHECK_EQ(*all.erase(all.upper_bound(1)), 4);
  const auto [first, last] = all.equal_range(4);
  const auto behind = all.erase(first, last);
  CHECK(behind == all.end());
  CHECK_EQ(digits(all), 1);
}

CONSTEXPR_20_TEST(flat_set, finds_keys_of_other_types) {
  const double halves[] = {0.5, 1.0, 1.5, 2.0};
  const hs::flat_set<double> numbers(halves, halves + 4);
  CHECK(numbers.contains(1.5));
  CHECK(!numbers.contains(1.25));
  CHECK_EQ(*numbers.lower_bound(1.25), 1.5);
  const int row[] = {1, 2, 3};
  const hs::flat_set<const int *> places{row + 2, row, row + 1};
  CHECK(places.contains(row + 1));
  CHECK_EQ(**places.upper_bound(row), 2);
}

CONSTEXPR_20_TEST(flat_set, finds_what_is_no_key) {
  finds_what_is_no_key<hs::flat_set<word, hs::less<>>>();
}

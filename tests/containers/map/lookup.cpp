// The functions that look for a key.
#include "../trees.hpp"

namespace hs = headstart;

// In both directions, and with a comparison of which the tree knows nothing.
CONSTEXPR_20_TEST(map, finds_a_key) {
  with_each_tree([](const auto &none) { finds_each_key(none, 5); });
  finds_each_key(hs::multiset<int, by_value>(), 5);
  finds_each_key(hs::set<int, hs::less<>>(), 5);
}
TEST(map, finds_a_key_in_any_order) {
  with_each_tree([](const auto &none) { finds_each_key(none); });
  finds_each_key(hs::set<int, by_value>());
  finds_each_key(hs::map<int, int, by_value>());
  finds_each_key(hs::set<int, hs::greater<int>>());
  finds_each_key(hs::multiset<int, hs::greater<>>());
  finds_each_key(hs::multimap<int, int, hs::greater<>>());
}
CONSTEXPR_20_TEST(map, finds_a_key_to_change_its_value) {
  finds_a_key_to_change_its_value<hs::multimap<int, int>>();
}

CONSTEXPR_20_TEST(map, finds_keys_of_other_types) {
  const double halves[] = {0.5, 1.0, 1.5, 2.0};
  const hs::set<double> numbers(halves, halves + 4);
  CHECK(numbers.contains(1.5));
  CHECK(!numbers.contains(1.25));
  CHECK_EQ(*numbers.lower_bound(1.25), 1.5);
  const int row[] = {1, 2, 3};
  const hs::set<const int *> places{row + 2, row, row + 1};
  CHECK(places.contains(row + 1));
  CHECK_EQ(**places.upper_bound(row), 2);
  enum class color : char { red, green, blue };
  const hs::map<color, int> colors{{color::blue, 3}, {color::red, 1}};
  CHECK_EQ(colors.at(color::blue), 3);
  CHECK(!colors.contains(color::green));
}

CONSTEXPR_20_TEST(map, finds_what_is_no_key) {
  using set = hs::set<word, hs::less<>>;
  finds_what_is_no_key<set>();
  set words{word{"ab"}, word{"ca"}};
  CHECK_EQ(words.extract('c').value().letters[0], 'c');
  CHECK_EQ(words.size(), 1U);
  CHECK(!words.extract('c'));
}

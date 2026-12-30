// The functions that look for a key.
#include "../trees.hpp"

namespace hs = headstart;

namespace {
/// Compares what a tree finds with what one sees who looks at all elements.
template <class C> HEADSTART_CONSTEXPR20 void finds(const C &all, int key) {
  hs::size_t smaller = 0;
  hs::size_t equal = 0;
  for (const auto &one : all) {
    smaller += all.key_comp()(key_of(one), key) ? 1 : 0;
    equal += key_of(one) == key ? 1 : 0;
  }
  auto lower = all.begin();
  for (; smaller > 0; --smaller) {
    ++lower;
  }
  auto upper = lower;
  for (hs::size_t i = 0; i < equal; ++i) {
    ++upper;
  }
  CHECK(all.lower_bound(key) == lower);
  CHECK(all.upper_bound(key) == upper);
  CHECK(all.equal_range(key).first == lower);
  CHECK(all.equal_range(key).second == upper);
  CHECK(all.find(key) == (equal != 0 ? lower : all.end()));
  CHECK_EQ(all.contains(key), equal != 0);
  CHECK_EQ(all.count(key), equal);
}
template <class C>
HEADSTART_CONSTEXPR20 void finds_each_key(const C &none, int count = 20) {
  C all = none;
  for (int i = 0; i < count; ++i) {
    for (int key = -1; key < 2 * count + 2; ++key) {
      finds(all, key);
    }
    all.insert(element<C>(i * 7 % count * 2));
    all.insert(element<C>(i * 3 % count * 2));
  }
}
struct by_value {
  constexpr bool operator()(int a, int b) const { return a < b; }
};
} // namespace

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
// The other form of each function, for a map that isn't const.
CONSTEXPR_20_TEST(map, finds_a_key_to_change_its_value) {
  hs::multimap<int, int> all{{1, 1}, {2, 2}, {2, 3}, {3, 4}};
  all.find(2)->second = 5;
  all.lower_bound(3)->second = 6;
  --all.upper_bound(2)->second;
  auto [first, last] = all.equal_range(2);
  for (; first != last; ++first) {
    first->second += 10;
  }
  CHECK((all == hs::multimap<int, int>{{1, 1}, {2, 15}, {2, 13}, {3, 5}}));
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

namespace {
/// Nothing can become a word but another word. Its first letter can be asked
/// for.
struct word {
  char letters[3];
  friend constexpr bool operator<(const word &a, const word &b) {
    return a.letters[0] != b.letters[0] ? a.letters[0] < b.letters[0]
                                        : a.letters[1] < b.letters[1];
  }
  friend constexpr bool operator<(const word &a, char b) {
    return a.letters[0] < b;
  }
  friend constexpr bool operator<(char a, const word &b) {
    return a < b.letters[0];
  }
};
} // namespace
// Several elements of a set may be equal to something else than an element.
CONSTEXPR_20_TEST(map, finds_what_is_no_key) {
  hs::set<word, hs::less<>> words{word{"ab"}, word{"ba"}, word{"bc"},
                                  word{"bd"}, word{"ca"}};
  CHECK_EQ(words.count('b'), 3U);
  CHECK_EQ(words.count('x'), 0U);
  CHECK(words.contains('c'));
  CHECK_EQ(words.find('b')->letters[1], 'a');
  CHECK_EQ(words.lower_bound('b')->letters[1], 'a');
  CHECK_EQ(words.upper_bound('b')->letters[0], 'c');
  auto [first, last] = words.equal_range('b');
  CHECK_EQ((++first)->letters[1], 'c');
  CHECK_EQ(last->letters[0], 'c');
  CHECK_EQ(words.erase('b'), 3U);
  CHECK_EQ(words.extract('c').value().letters[0], 'c');
  CHECK_EQ(words.size(), 1U);
  CHECK(!words.extract('c'));
}

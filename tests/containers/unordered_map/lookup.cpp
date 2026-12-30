// The functions that look for a key.
#include "../tables.hpp"

#include <headstart/string.hpp>
#include <headstart/string_view.hpp>

namespace hs = headstart;

namespace {
/// Compares what a table finds with what one sees who looks at all elements.
template <class C> HEADSTART_CONSTEXPR20 void finds(const C &all, int key) {
  hs::size_t equal = 0;
  for (const auto &one : all) {
    equal += key_of(one) == key ? 1 : 0;
  }
  CHECK_EQ(all.count(key), equal);
  CHECK_EQ(all.contains(key), equal != 0);
  auto [first, last] = all.equal_range(key);
  CHECK(all.find(key) == first);
  CHECK_EQ(first == all.end(), equal == 0);
  for (; first != last; ++first) {
    CHECK_EQ(key_of(*first), key);
    --equal;
  }
  CHECK_EQ(equal, 0U);
}
template <class C>
HEADSTART_CONSTEXPR20 void finds_each_key(const C &none, int count) {
  C all = none;
  for (int i = 0; i < count; ++i) {
    for (int key = 0; key < 2 * count + 2; ++key) {
      finds(all, key);
    }
    all.insert(element<C>(i * 7 % count * 2));
    all.insert(element<C>(i * 3 % count * 2));
  }
  while (!all.empty()) {
    all.erase(key_of(*all.begin()));
    for (int key = 0; key < 2 * count + 2; ++key) {
      finds(all, key);
    }
  }
}
} // namespace

CONSTEXPR_20_TEST(unordered_map, finds_a_key) {
  with_each_table([](const auto &none) { finds_each_key(none, 5); });
}
CONSTEXPR_20_TEST(unordered_map, finds_a_key_behind_a_full_group) {
  hs::unordered_set<int, bad_hash<1>> all;
  for (int i = 0; i < 16; ++i) {
    all.insert(i);
  }
  for (int i = 0; i < 18; ++i) {
    finds(all, i);
  }
  for (int i = 0; i < 16; i += 2) {
    all.erase(i);
    finds(all, i);
    finds(all, 15);
  }
}
TEST(unordered_map, finds_a_key_with_any_hash) {
  with_each_table([](const auto &none) { finds_each_key(none, 40); });
  finds_each_key(hs::unordered_set<int, bad_hash<1>>(), 40);
  finds_each_key(hs::unordered_multiset<int, bad_hash<1>>(), 40);
  finds_each_key(hs::unordered_map<int, int, bad_hash<3>>(), 40);
  finds_each_key(hs::unordered_multimap<int, int, bad_hash<3>>(), 40);
}
// The other form of each function, for a map that isn't const.
CONSTEXPR_20_TEST(unordered_map, finds_a_key_to_change_its_value) {
  hs::unordered_multimap<int, int> all{{1, 1}, {2, 2}, {2, 3}, {3, 4}};
  all.find(1)->second = 5;
  auto [first, last] = all.equal_range(2);
  for (; first != last; ++first) {
    first->second += 10;
  }
  CHECK((all ==
         hs::unordered_multimap<int, int>{{1, 5}, {2, 13}, {2, 12}, {3, 4}}));
}

CONSTEXPR_20_TEST(unordered_map, finds_keys_of_other_types) {
  const double halves[] = {0.0, 0.5, 1.0, 1.5};
  const hs::unordered_set<double> numbers(halves, halves + 4);
  CHECK(numbers.contains(1.5));
  CHECK(numbers.contains(-0.0));
  CHECK(!numbers.contains(1.25));
  enum class color : char { red, green, blue };
  const hs::unordered_map<color, int> colors{{color::blue, 3}, {color::red, 1}};
  CHECK_EQ(colors.at(color::blue), 3);
  CHECK(!colors.contains(color::green));
  const hs::unordered_set<bool> both{true, false, true};
  CHECK_EQ(both.size(), 2U);
}
// No constant can know where an object is.
TEST(unordered_map, finds_a_pointer) {
  const int row[] = {1, 2, 3};
  const hs::unordered_set<const int *> places{row, row + 1};
  CHECK(places.contains(row + 1));
  CHECK(!places.contains(row + 2));
}

namespace {
struct hash_of_text {
  using is_transparent = void;
  constexpr hs::size_t operator()(hs::string_view text) const {
    return hs::hash<hs::string_view>()(text);
  }
};
} // namespace
CONSTEXPR_20_TEST(unordered_map, finds_what_is_like_a_key) {
  hs::unordered_multimap<hs::string, int, hash_of_text, hs::equal_to<>> all{
      {"one", 1}, {"two", 2}, {"two", 22}};
  const hs::string_view two = "two";
  CHECK_EQ(all.count(two), 2U);
  CHECK(all.contains("one"));
  CHECK(!all.contains("three"));
  CHECK_EQ(all.find("one")->second, 1);
  CHECK(all.find("three") == all.end());
  CHECK(all.equal_range(two).second != all.equal_range(two).first);
  CHECK_EQ(all.bucket("one"), all.bucket(hs::string("one")));
  const auto &same = all;
  CHECK_EQ(same.find("one")->second, 1);
  CHECK(same.equal_range("three").first == same.end());
  CHECK_EQ(all.extract("one").mapped(), 1);
  CHECK_EQ(all.erase(two), 2U);
  CHECK(all.empty());
}
namespace {
struct same_label {
  constexpr bool operator()(const label &a, const label &b) const {
    return a.number == b.number;
  }
};
} // namespace
// Both functions have to take it. Otherwise there is a key for each search.
CONSTEXPR_20_TEST(unordered_map, makes_a_key_if_one_function_wants_it) {
  int made = 0;
  hs::unordered_set<label, hash_of_number, same_label> all;
  const ask one{1, &made};
  all.insert(one);
  CHECK_EQ(made, 1);
  CHECK(all.contains(one));
  CHECK_EQ(made, 2);
}

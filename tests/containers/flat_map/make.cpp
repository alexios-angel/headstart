// How flat maps are made of keys and values, and which types come out.
#include "../flats.hpp"

#include <headstart/deque.hpp>
#include <headstart/map.hpp>
#include <headstart/tuple.hpp>

namespace hs = headstart;

namespace {
using map = hs::flat_map<int, int>;
using multimap = hs::flat_multimap<int, int>;
using row = hs::vector<int>;
} // namespace

CONSTEXPR_20_TEST(flat_map, of_pairs) {
  using number = hs::pair<int, int>;
  const number numbers[] = {{3, 1}, {1, 2}, {3, 3}, {2, 4}};
  const map all(numbers, numbers + 4);
  CHECK((all == map{{1, 2}, {2, 4}, {3, 1}}));
  CHECK((all == map(hs::from_range, numbers)));
  const multimap many(numbers, numbers + 4);
  CHECK((many == multimap{{1, 2}, {2, 4}, {3, 1}, {3, 3}}));
  // An element of another map is also a pair, if not of the same type.
  CHECK((all == map(many.begin(), many.end())));
  CHECK((all == map(hs::from_range, many)));
  const hs::map<int, int> nodes(all.begin(), all.end());
  CHECK((all == map(nodes.begin(), nodes.end())));
  const hs::tuple<int, int> tuples[] = {{3, 1}, {1, 2}, {2, 4}};
  CHECK((all == map(tuples, tuples + 3)));
}

BY_VALUE_TEST(flat_map, of_keys_and_values) {
  const row keys{3, 1, 3, 2};
  const row values{30, 10, 31, 20};
  const map all(keys, values);
  CHECK((all.keys() == row{1, 2, 3}));
  CHECK((all.values() == row{10, 20, 30}));
  const multimap many(keys, values);
  CHECK((many.keys() == row{1, 2, 3, 3}));
  CHECK((many.values() == row{10, 20, 30, 31}));
  using down = hs::flat_map<int, int, hs::greater<int>>;
  CHECK((down(keys, values).values() == row{30, 20, 10}));
  const down sorted(hs::sorted_unique, row{2, 1}, row{20, 10});
  CHECK_EQ(digits(sorted), 21);
  CHECK_EQ(sorted.at(1), 10);
}
// Nothing is compared if somebody says that the keys are sorted.
BY_VALUE_TEST(flat_map, asks_nothing_about_sorted_keys) {
  using counted = hs::flat_map<int, int, counting>;
  using hs::sorted_unique;
  int asked = 0;
  const counting less{&asked};
  const row keys{1, 2, 4};
  CHECK_EQ(digits(counted(sorted_unique, keys, keys, less)), 124);
  CHECK_EQ(
      digits(counted(sorted_unique, keys, keys, less, hs::allocator<int>())),
      124);
  CHECK_EQ(digits(counted(sorted_unique, {{1, 1}, {2, 2}, {4, 4}}, less)), 124);
  CHECK_EQ(asked, 0);
}

// A map can be in itself, and in a vector that grows.
namespace {
struct folder {
  hs::flat_map<int, folder> folders;
  int files = 0;
};
} // namespace
CONSTEXPR_20_TEST(flat_map, of_maps) {
  folder root;
  root.folders[1].folders[2].files = 7;
  const folder copy = root;
  root.folders.clear();
  CHECK_EQ(copy.folders.at(1).folders.at(2).files, 7);
  hs::vector<map> all;
  for (int i = 0; i < 9; ++i) {
    all.push_back({{i, i}});
  }
  CHECK_EQ(all[8].at(8), 8);
}

// Keys and values can forbid to ask for their addresses.
namespace {
struct secret {
  int value;
  template <class T> friend void operator&(T &&) = delete;
  friend constexpr bool operator<(const secret &a, const secret &b) {
    return a.value < b.value;
  }
};
} // namespace
CONSTEXPR_20_TEST(flat_map, of_what_forbids_addresses) {
  hs::flat_map<secret, secret> all;
  all[secret{1}] = secret{2};
  all.insert({secret{3}, secret{4}});
  hs::flat_map<secret, secret> copy;
  copy = all;
  all = static_cast<hs::flat_map<secret, secret> &&>(copy);
  all.erase(secret{1});
  CHECK_EQ(all.find(secret{3})->second.value, 4);
  CHECK_EQ(all.size(), 1U);
}

CONSTEXPR_20_TEST(flat_map, compares_elements_by_their_keys) {
  const map all{{1, 9}, {2, 8}};
  CHECK(all.value_comp()(all.begin()[0], all.begin()[1]));
  CHECK(!all.value_comp()(all.begin()[1], all.begin()[0]));
  CHECK(all.key_comp()(1, 2));
  // Whole maps are compared with their values, and not with key_comp().
  using down = hs::flat_map<int, int, hs::greater<int>>;
  is_smaller(down{{1, 1}, {2, 2}}, down{{1, 1}, {2, 3}});
  is_smaller(down{{1, 1}, {2, 2}}, down{{3, 1}});
  is_smaller(hs::flat_multimap<int, char>{{1, 'a'}, {1, 'b'}},
             hs::flat_multimap<int, char>{{1, 'b'}, {1, 'a'}});
}

namespace {
using down = hs::greater<int>;
using alloc = hs::allocator<char>;
using numbers = hs::vector<long>;
using pages = hs::deque<long>;
using found = hs::flat_map<int, long>;
using found_down = hs::flat_map<int, long, down>;
} // namespace
BY_VALUE_TEST(flat_map, finds_its_type_from_containers) {
  using hs::sorted_unique;
  const row keys{1};
  const numbers values{2};
  is_a<found>(hs::flat_map(keys, values));
  is_a<found_down>(hs::flat_map(keys, values, down()));
  is_a<found>(hs::flat_map(keys, values, alloc()));
  is_a<found_down>(hs::flat_map(keys, values, down(), alloc()));
  is_a<hs::flat_map<int, long, hs::less<int>, row, pages>>(
      hs::flat_map(row(), pages()));
  is_a<found>(hs::flat_map(sorted_unique, keys, values));
  is_a<found_down>(hs::flat_map(sorted_unique, keys, values, down()));
  is_a<found>(hs::flat_map(sorted_unique, keys, values, alloc()));
  is_a<found_down>(hs::flat_map(sorted_unique, keys, values, down(), alloc()));
  is_a<found>(hs::flat_map(found()));
  is_a<found>(hs::flat_map(found(), alloc()));
  // Two rows of the same type are no iterators.
  is_a<map>(hs::flat_map(keys, keys));
}
CONSTEXPR_20_TEST(flat_map, finds_its_type_from_pairs) {
  using hs::sorted_unique;
  using pair = hs::pair<int, long>;
  const pair some[] = {{1, 2}};
  const hs::pair<const int, long> fixed[] = {{1, 2}};
  const hs::tuple<int, long> tuples[] = {{1, 2}};
  is_a<found>(hs::flat_map(some, some + 1));
  is_a<found>(hs::flat_map(fixed, fixed + 1));
  is_a<found>(hs::flat_map(tuples, tuples + 1));
  is_a<found_down>(hs::flat_map(some, some + 1, down()));
  is_a<found>(hs::flat_map(sorted_unique, some, some + 1));
  is_a<found_down>(hs::flat_map(sorted_unique, some, some + 1, down()));
  is_a<found>(hs::flat_map(hs::from_range, some));
  is_a<found_down>(hs::flat_map(hs::from_range, some, down()));
  is_a<found_down>(hs::flat_map(hs::from_range, some, down(), alloc()));
  is_a<found>(hs::flat_map(hs::from_range, some, alloc()));
  is_a<found>(hs::flat_map(hs::from_range, found()));
  const hs::flat_map all{pair(3, 4), pair(1, 2), pair(2, 6)};
  are_found_in_braces<found>(hs::flat_map{pair(1, 2)}, all, hs::flat_map{all});
  is_a<found>(hs::flat_map({pair(1, 2)}));
  is_a<found_down>(hs::flat_map({pair(1, 2)}, down()));
  is_a<found>(hs::flat_map(sorted_unique, {pair(1, 2)}));
  is_a<found_down>(hs::flat_map(sorted_unique, {pair(1, 2)}, down()));
}
BY_VALUE_TEST(flat_map, finds_the_type_of_a_multimap) {
  using hs::sorted_equivalent;
  using pair = hs::pair<int, long>;
  using many = hs::flat_multimap<int, long>;
  using many_down = hs::flat_multimap<int, long, down>;
  const row keys{1, 1};
  const numbers values{2, 3};
  const pair some[] = {{1, 2}, {1, 3}};
  is_a<many>(hs::flat_multimap(keys, values));
  is_a<many_down>(hs::flat_multimap(keys, values, down(), alloc()));
  is_a<many>(hs::flat_multimap(sorted_equivalent, keys, values, alloc()));
  is_a<many>(hs::flat_multimap(some, some + 2));
  is_a<many_down>(hs::flat_multimap(sorted_equivalent, some, some + 2, down()));
  is_a<many>(hs::flat_multimap(hs::from_range, some));
  is_a<many_down>(hs::flat_multimap(hs::from_range, some, down()));
  is_a<many>(hs::flat_multimap(hs::from_range, some, alloc()));
  const hs::flat_multimap all{pair(3, 4), pair(1, 2), pair(1, 6)};
  are_found_in_braces<many>(hs::flat_multimap{pair(1, 2)}, all,
                            hs::flat_multimap{all});
  is_a<many>(hs::flat_multimap(sorted_equivalent, {pair(1, 2)}));
  is_a<many>(hs::flat_multimap(many(), alloc()));
}

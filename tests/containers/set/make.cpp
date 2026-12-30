// What only a set has. The rest is tested together with map.
#include "../trees.hpp"

#include <headstart/vector.hpp>

namespace hs = headstart;

CONSTEXPR_20_TEST(set, finds_its_type) {
  using down = hs::greater<int>;
  using alloc = hs::allocator<int>;
  const int row[] = {1, 2};
  const hs::set<int> source;
  is_a<hs::set<int>>(hs::set(row, row + 1));
  is_a<hs::set<int, down>>(hs::set(row, row + 1, down()));
  is_a<hs::set<int, down>>(hs::set(row, row + 1, down(), alloc()));
  is_a<hs::set<int>>(hs::set(row, row + 1, alloc()));
  is_a<hs::set<int>>(hs::set(hs::from_range, row));
  is_a<hs::set<int, down>>(hs::set(hs::from_range, row, down()));
  is_a<hs::set<int>>(hs::set(hs::from_range, row, alloc()));
  is_a<hs::set<int>>(hs::set({1, 2}));
  is_a<hs::set<int, down>>(hs::set({1, 2}, down()));
  is_a<hs::set<int>>(hs::set({1, 2}, alloc()));
  is_a<hs::set<int>>(hs::set(source));
  is_a<hs::set<int>>(hs::set(source, alloc()));
  is_a<hs::multiset<int, down>>(hs::multiset(row, row + 1, down()));
  is_a<hs::multiset<int>>(hs::multiset(row, row + 1, alloc()));
  is_a<hs::multiset<int>>(hs::multiset(hs::from_range, row));
  is_a<hs::multiset<int>>(hs::multiset(hs::from_range, row, alloc()));
  is_a<hs::multiset<int>>(hs::multiset({1, 2}));
  is_a<hs::multiset<int>>(hs::multiset({1, 2}, alloc()));
}

// An element is only made if nothing equal is there.
CONSTEXPR_20_TEST(set, makes_an_element_only_when_it_has_to) {
  int made = 0;
  hs::set<label, hs::less<>> all;
  const ask one{1, &made};
  CHECK(all.insert(one).second);
  CHECK(!all.insert(one).second);
  CHECK(all.insert(all.end(), one) == all.begin());
  CHECK_EQ(made, 1);
  CHECK(all.insert(ask{3, &made}).second);
  CHECK_EQ(all.insert(all.end(), ask{2, &made})->number, 2);
  CHECK_EQ(made, 3);
  CHECK_EQ(all.size(), 3U);
}
// Without such a comparison, there has to be an element first.
CONSTEXPR_20_TEST(set, makes_an_element_of_other_types) {
  hs::set<hs::vector<int>> rows;
  CHECK(rows.insert({1, 2}).second);
  CHECK(rows.emplace(2, 1).second);
  CHECK(!rows.emplace(2, 1).second);
  CHECK(!rows.insert({1, 1}).second);
  CHECK_EQ(rows.size(), 2U);
  hs::multiset<long> numbers;
  numbers.insert(1);
  numbers.insert(numbers.begin(), 1);
  CHECK_EQ(numbers.count(1), 2U);
}

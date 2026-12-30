// The iterator of a flat map, which gives a pair of references.
#include "../flats.hpp"

#include <headstart/compare.hpp>

#include <algorithm>
#include <iterator>

namespace hs = headstart;

using map = hs::flat_map<int, int>;
using iterator = map::iterator;
using const_iterator = map::const_iterator;

/// The keys from 0 to 9, each with ten times itself as its value.
static HEADSTART_CONSTEXPR20 map ten_numbers() {
  map all;
  for (int i = 0; i < 10; ++i) {
    all.emplace(i, 10 * i);
  }
  return all;
}

CONSTEXPR_20_TEST(flat_map, steps_from_pair_to_pair) {
  map all = ten_numbers();
  const map &same = all;
  int number = 0;
  for (iterator at = all.begin(); at != all.end(); at++) {
    CHECK_EQ(at->first, number);
    CHECK_EQ(at->second, 10 * number);
    ++number;
  }
  for (const_iterator at = same.end(); at != same.begin();) {
    CHECK_EQ((*--at).first, --number);
  }
  for (auto at = all.crbegin(); at != all.crend(); ++at) {
    CHECK_EQ(at->first, 9 - number);
    CHECK_EQ((*at).second, 90 - 10 * number);
    ++number;
  }
  const_iterator at = all.begin();
  CHECK_EQ((*at++).first, 0);
  CHECK_EQ((*at--).first, 1);
  CHECK(at == all.cbegin());
  CHECK(const_iterator() == const_iterator());
}
/// Compares two places in the map, and goes from one to the other.
static HEADSTART_CONSTEXPR20 void jumps(map &all, int from, int to) {
  iterator a = all.begin() + from;
  const const_iterator b = to + all.cbegin();
  CHECK_EQ(b - a, to - from);
  CHECK(a + (to - from) == b);
  CHECK(b - (to - from) == a);
  CHECK((a < b) == (from < to));
  CHECK((b <= a) == (to <= from));
  CHECK((a > b) == (from > to));
  CHECK((b >= a) == (to >= from));
  CHECK((a != b) == (from != to));
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
  CHECK((a <=> b) == (from <=> to));
#endif
  if (to < 10) {
    CHECK_EQ(a[to - from].second, 10 * to);
  }
  a += to - from;
  CHECK(a == b);
  a -= to - from;
  CHECK_EQ(a - all.begin(), from);
}
CONSTEXPR_20_TEST(flat_map, jumps_from_pair_to_pair) {
  map all = ten_numbers();
  for (int from = 0; from <= 10; ++from) {
    for (int to = 0; to <= 10; to += 1 + from % 3) {
      jumps(all, from, to);
    }
  }
}
CONSTEXPR_20_TEST(flat_map, writes_through_an_iterator) {
  map all = ten_numbers();
  all.begin()->second = 1;
  (*(all.begin() + 1)).second = 2;
  all.begin()[2].second = 3;
  all.rbegin()->second = 4;
  auto [key, value] = all.begin()[3];
  value = key;
  CHECK((all.values() == hs::vector<int>{1, 2, 3, 3, 40, 50, 60, 70, 80, 4}));
  for (auto [number, value_of_it] : all) {
    value_of_it = number;
  }
  CHECK(all.values() == all.keys());
}
CONSTEXPR_20_TEST(flat_map, has_an_iterator_for_everybody) {
  using hs::is_same_v;
  static_assert(is_same_v<iterator::reference, hs::pair<const int &, int &>>);
  static_assert(
      is_same_v<const_iterator::reference, hs::pair<const int &, const int &>>);
  static_assert(is_same_v<iterator::value_type, hs::pair<int, int>>);
  static_assert(is_same_v<decltype(iterator()->first), const int &>);
  static_assert(
      is_same_v<iterator::iterator_category, std::input_iterator_tag>);
  static_assert(hs::is_convertible_v<iterator, const_iterator>);
  static_assert(!hs::is_convertible_v<const_iterator, iterator>);
#if defined(__cpp_lib_ranges)
  static_assert(std::random_access_iterator<iterator>);
  static_assert(std::random_access_iterator<const_iterator>);
  static_assert(!std::contiguous_iterator<iterator>);
  static_assert(std::sized_sentinel_for<const_iterator, iterator>);
#endif
}
#if defined(__cpp_lib_ranges)
// The algorithms of std aren't constexpr in every version.
TEST(flat_map, works_with_algorithms_of_std) {
  const map all = ten_numbers();
  const auto found = std::ranges::find_if(
      all, [](const auto &one) { return one.second == 40; });
  CHECK_EQ(found->first, 4);
  CHECK(std::ranges::is_sorted(all, {}, [](auto one) { return one.first; }));
  const auto place = std::ranges::lower_bound(
      all, 70, {}, [](const auto &one) { return one.second; });
  CHECK_EQ(place - all.begin(), 7);
}
#endif

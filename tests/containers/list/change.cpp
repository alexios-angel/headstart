#include "check.hpp"

#include <headstart/list.hpp>

namespace hs = headstart;

using ints = hs::list<int>;

/// The place of the element with this number.
template <class List> constexpr auto at(List &all, int number) {
  auto place = all.begin();
  for (; number > 0; --number) {
    ++place;
  }
  return place;
}
/// The number of the element at a place.
HEADSTART_CONSTEXPR20 int number_of(const ints &all,
                                    ints::const_iterator place) {
  int number = 0;
  for (auto one = all.begin(); one != place; ++one) {
    ++number;
  }
  return number;
}

CONSTEXPR_20_TEST(list, grows_at_both_ends) {
  ints all;
  const int one = 1;
  all.push_back(one);
  all.push_back(2);
  CHECK_EQ(all.emplace_back(3), 3);
  const int zero = 0;
  all.push_front(zero);
  all.push_front(-1);
  CHECK_EQ(all.emplace_front(-2), -2);
  CHECK(all == ints{-2, -1, 0, 1, 2, 3});
  CHECK_EQ(all.front(), -2);
  CHECK_EQ(all.back(), 3);
  all.pop_back();
  all.pop_front();
  CHECK(all == ints{-1, 0, 1, 2});
  all.front() = 5;
  all.back() = 6;
  CHECK(all == ints{5, 0, 1, 6});
  while (!all.empty()) {
    all.pop_front();
  }
  CHECK_EQ(all.size(), 0U);
}

CONSTEXPR_20_TEST(list, inserts) {
  ints all{1, 5};
  const int seven = 7;
  CHECK_EQ(number_of(all, all.insert(at(all, 1), 2)), 1);
  CHECK_EQ(number_of(all, all.insert(at(all, 2), {3, 4})), 2);
  CHECK_EQ(number_of(all, all.insert(all.end(), seven)), 5);
  CHECK_EQ(number_of(all, all.insert(all.begin(), 2, 0)), 0);
  CHECK(all == ints{0, 0, 1, 2, 3, 4, 5, 7});
  CHECK_EQ(number_of(all, all.insert(at(all, 3), 0, 9)), 3);
  CHECK_EQ(number_of(all, all.insert(at(all, 3), &seven, &seven)), 3);
  CHECK_EQ(number_of(all, all.emplace(at(all, 7), 6)), 7);
  CHECK(all == ints{0, 0, 1, 2, 3, 4, 5, 6, 7});
  CHECK_EQ(all.size(), 9U);
}

CONSTEXPR_20_TEST(list, takes_away) {
  ints all{0, 1, 2, 3, 4, 5, 6, 7};
  CHECK_EQ(number_of(all, all.erase(all.begin())), 0);
  CHECK_EQ(number_of(all, all.erase(at(all, 6))), 6);
  CHECK_EQ(number_of(all, all.erase(at(all, 1), at(all, 3))), 1);
  CHECK(all == ints{1, 4, 5, 6});
  CHECK_EQ(number_of(all, all.erase(all.begin(), all.begin())), 0);
  CHECK_EQ(number_of(all, all.erase(all.end(), all.end())), 4);
  CHECK_EQ(all.size(), 4U);
  CHECK_EQ(hs::erase(all, 5), 1U);
  CHECK_EQ(hs::erase_if(all, [](int i) { return i > 3; }), 2U);
  CHECK(all == ints{1});
  all.clear();
  CHECK(all.empty());
  CHECK(all.begin() == all.end());
  all.clear();
  all.push_back(3);
  CHECK(all == ints{3});
}

CONSTEXPR_20_TEST(list, changes_its_size) {
  ints all{1, 2, 3};
  const int *const place = &all.front();
  all.resize(5);
  CHECK(all == ints{1, 2, 3, 0, 0});
  all.resize(6, 4);
  CHECK(all == ints{1, 2, 3, 0, 0, 4});
  all.resize(2);
  CHECK(all == ints{1, 2});
  all.resize(1, 9);
  CHECK(all == ints{1});
  all.resize(1);
  all.resize(1, 9);
  CHECK(all == ints{1});
  CHECK(&all.front() == place);
  all.resize(0);
  CHECK(all.empty());
}

CONSTEXPR_20_TEST(list, takes_other_elements) {
  const int numbers[] = {5, 6, 7, 8, 9};
  ints all{1, 2, 3};
  const int *const place = &all.front();
  all.assign(numbers, numbers + 2);
  CHECK(all == ints{5, 6});
  all.assign(numbers, numbers + 5);
  CHECK(all == ints{5, 6, 7, 8, 9});
  all.assign(2, 4);
  CHECK(all == ints{4, 4});
  all.assign(6, 1);
  CHECK(all == ints(6, 1));
  all.assign({3, 2, 1});
  CHECK(all == ints{3, 2, 1});
  CHECK(&all.front() == place); // A node that is there is used again.
  all.assign(numbers, numbers);
  CHECK(all.empty());
}

CONSTEXPR_20_TEST(list, takes_ranges) {
  const short numbers[] = {5, 6, 7};
  ints all{1};
  all.append_range(numbers);
  CHECK(all == ints{1, 5, 6, 7});
  all.prepend_range(numbers);
  CHECK(all == ints{5, 6, 7, 1, 5, 6, 7});
  CHECK_EQ(number_of(all, all.insert_range(at(all, 1), numbers)), 1);
  CHECK(all == ints{5, 5, 6, 7, 6, 7, 1, 5, 6, 7});
  all.assign_range(numbers);
  CHECK(all == ints{5, 6, 7});
}

// Its own elements are arguments like others.
CONSTEXPR_20_TEST(list, takes_its_own_elements) {
  ints all{1, 2, 3};
  all.push_back(all.front());
  all.push_front(all.back());
  all.insert(at(all, 1), 2, all.back());
  all.insert(all.begin(), all.begin(), all.end());
  CHECK(all == ints{1, 1, 1, 1, 2, 3, 1, 1, 1, 1, 1, 2, 3, 1});
  CHECK_EQ(all.remove(all.front()), 10U);
  CHECK(all == ints{2, 3, 2, 3});
  CHECK_EQ(hs::erase(all, all.back()), 2U);
  CHECK(all == ints{2, 2});
}

CONSTEXPR_20_TEST(list, exchanges_all_elements) {
  ints a{1, 2};
  ints b{3};
  ints none;
  const int *const place = &a.front();
  a.swap(b);
  CHECK(&b.front() == place);
  swap(a, b);
  CHECK(&a.front() == place);
  hs::swap(a, b);
  CHECK(a == ints{3});
  CHECK(b == ints{1, 2});
  a.swap(none);
  CHECK(a.empty());
  CHECK(a.begin() == a.end());
  CHECK(none == ints{3});
  a.swap(none);
  CHECK(none.begin() == none.end());
  CHECK(a == ints{3});
  a.swap(a);
  CHECK(a == ints{3});
  static_assert(noexcept(a.swap(b)));
  static_assert(noexcept(swap(a, b)));
}

CONSTEXPR_20_TEST(list, walks_both_ways) {
  ints all{1, 2, 3};
  int digits = 0;
  for (const int i : all) {
    digits = digits * 10 + i;
  }
  for (auto it = all.crbegin(); it != all.crend(); ++it) {
    digits = digits * 10 + *it;
  }
  CHECK_EQ(digits, 123321);
  *all.rbegin() = 9;
  auto it = all.begin();
  *it++ = 8;
  CHECK_EQ(*it--, 2);
  const ints::const_iterator same = it;
  CHECK(same == it);
  CHECK(it == same);
  CHECK(!(it != same));
  CHECK(all == ints{8, 2, 9});
  CHECK(all.cbegin() == same);
  CHECK(ints::iterator() == ints::iterator());
}

#include "check.hpp"

#include <headstart/forward_list.hpp>

namespace hs = headstart;

using ints = hs::forward_list<int>;

/// The place of the element with this number, or before_begin() for -1.
template <class List> constexpr auto at(List &all, int number) {
  auto place = all.before_begin();
  for (; number >= 0; --number) {
    ++place;
  }
  return place;
}
/// The number of the element at a place, or -1 for before_begin().
HEADSTART_CONSTEXPR20 int number_of(const ints &all,
                                    ints::const_iterator place) {
  int number = -1;
  for (auto one = all.before_begin(); one != place; ++one) {
    ++number;
  }
  return number;
}

CONSTEXPR_20_TEST(forward_list, grows_at_its_front) {
  ints all;
  const int one = 1;
  all.push_front(one);
  all.push_front(0);
  CHECK_EQ(all.emplace_front(-1), -1);
  CHECK(all == ints{-1, 0, 1});
  all.front() = 5;
  const ints &same = all;
  CHECK_EQ(same.front(), 5);
  all.pop_front();
  CHECK(all == ints{0, 1});
  all.pop_front();
  all.pop_front();
  CHECK(all.empty());
}

CONSTEXPR_20_TEST(forward_list, inserts) {
  ints all;
  const int seven = 7;
  CHECK_EQ(number_of(all, all.insert_after(all.before_begin(), 1)), 0);
  CHECK_EQ(number_of(all, all.insert_after(at(all, 0), seven)), 1);
  CHECK_EQ(number_of(all, all.insert_after(at(all, 0), {2, 3, 4})), 3);
  CHECK_EQ(number_of(all, all.insert_after(at(all, -1), 2, 0)), 1);
  CHECK(all == ints{0, 0, 1, 2, 3, 4, 7});
  CHECK_EQ(number_of(all, all.insert_after(at(all, 3), 0, 9)), 3);
  CHECK_EQ(number_of(all, all.insert_after(at(all, -1), 0, 9)), -1);
  CHECK_EQ(number_of(all, all.insert_after(at(all, 3), &seven, &seven)), 3);
  CHECK_EQ(number_of(all, all.emplace_after(at(all, 5), 6)), 6);
  CHECK(all == ints{0, 0, 1, 2, 3, 4, 6, 7});
}

CONSTEXPR_20_TEST(forward_list, takes_away) {
  ints all{0, 1, 2, 3, 4, 5, 6, 7};
  CHECK_EQ(number_of(all, all.erase_after(all.before_begin())), 0);
  CHECK_EQ(number_of(all, all.erase_after(at(all, 4))), 5);
  CHECK(all.erase_after(at(all, 4)) == all.end());
  CHECK_EQ(number_of(all, all.erase_after(at(all, 0), at(all, 3))), 1);
  CHECK(all == ints{1, 4, 5});
  CHECK_EQ(number_of(all, all.erase_after(at(all, 1), at(all, 2))), 2);
  CHECK_EQ(number_of(all, all.erase_after(at(all, 1), at(all, 1))), 1);
  CHECK(all == ints{1, 4, 5});
  CHECK_EQ(hs::erase(all, 5), 1U);
  CHECK_EQ(hs::erase_if(all, [](int i) { return i > 3; }), 1U);
  CHECK(all == ints{1});
  all.clear();
  CHECK(all.empty());
  all.clear();
  all.push_front(3);
  CHECK(all.erase_after(all.before_begin(), all.end()) == all.end());
  CHECK(all.empty());
}

CONSTEXPR_20_TEST(forward_list, changes_its_size) {
  ints all{1, 2, 3};
  const int *const place = &all.front();
  all.resize(5);
  CHECK(all == ints{1, 2, 3, 0, 0});
  all.resize(6, 4);
  CHECK(all == ints{1, 2, 3, 0, 0, 4});
  all.resize(2);
  CHECK(all == ints{1, 2});
  all.resize(1, 9);
  all.resize(1);
  all.resize(1, 9);
  CHECK(all == ints{1});
  CHECK(&all.front() == place);
  all.resize(0);
  CHECK(all.empty());
}

CONSTEXPR_20_TEST(forward_list, takes_other_elements) {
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

CONSTEXPR_20_TEST(forward_list, takes_ranges) {
  const short numbers[] = {5, 6, 7};
  ints all{1};
  all.prepend_range(numbers);
  CHECK(all == ints{5, 6, 7, 1});
  CHECK_EQ(number_of(all, all.insert_range_after(at(all, 0), numbers)), 3);
  CHECK(all == ints{5, 5, 6, 7, 6, 7, 1});
  all.assign_range(numbers);
  CHECK(all == ints{5, 6, 7});
  const short *const none = numbers;
  CHECK_EQ(number_of(all, all.insert_after(at(all, 1), none, none)), 1);
}

// Its own elements are arguments like others.
CONSTEXPR_20_TEST(forward_list, takes_its_own_elements) {
  ints all{1, 2, 3};
  all.push_front(all.front());
  all.insert_after(at(all, 2), 2, all.front());
  all.insert_after(all.before_begin(), all.begin(), all.end());
  CHECK(all == ints{1, 1, 2, 1, 1, 3, 1, 1, 2, 1, 1, 3});
  CHECK_EQ(all.remove(all.front()), 8U);
  CHECK(all == ints{2, 3, 2, 3});
  CHECK_EQ(hs::erase(all, *++all.begin()), 2U);
  CHECK(all == ints{2, 2});
}

CONSTEXPR_20_TEST(forward_list, exchanges_all_elements) {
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
  CHECK(none == ints{3});
  none.swap(none);
  CHECK(none == ints{3});
  static_assert(noexcept(a.swap(b)));
  static_assert(noexcept(swap(a, b)));
}

CONSTEXPR_20_TEST(forward_list, walks_forward) {
  ints all{1, 2, 3};
  int digits = 0;
  for (auto it = all.cbegin(); it != all.cend(); ++it) {
    digits = digits * 10 + *it;
  }
  CHECK_EQ(digits, 123);
  auto it = all.before_begin();
  CHECK(it == all.cbefore_begin());
  *++it = 8;
  CHECK_EQ(*it++, 8);
  const ints::const_iterator same = it;
  CHECK(same == it);
  CHECK(!(it != same));
  CHECK(all == ints{8, 2, 3});
  CHECK(ints::iterator() == ints::iterator());
}

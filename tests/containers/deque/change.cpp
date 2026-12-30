#include "../pages.hpp"

namespace hs = headstart;

template <class T> HEADSTART_CONSTEXPR20 void grows_and_shrinks(int count) {
  hs::deque<T> all;
  for (int i = 1; i <= count; ++i) {
    all.push_back(T(i));
    CHECK(all.emplace_front(-i) == T(-i));
    CHECK_EQ(all.size(), static_cast<hs::size_t>(2 * i));
    CHECK(all.back() == T(i));
    CHECK(all.front() == T(-i));
    CHECK(all[static_cast<hs::size_t>(i)] == T(1));
  }
  for (int i = count; i > 0; --i) {
    CHECK(all.back() == T(i));
    CHECK(all.front() == T(-i));
    all.pop_back();
    all.pop_front();
  }
  CHECK(all.empty());
}
CONSTEXPR_20_TEST(deque, grows_at_both_ends) {
  grows_and_shrinks<large>(40);
  grows_and_shrinks<int>(300);
}
// What comes at one end goes at the other one.
CONSTEXPR_20_TEST(deque, is_a_queue) {
  hs::deque<large> all;
  for (int i = 0; i < 100; ++i) {
    all.push_back(i);
    if (i >= 10) {
      CHECK_EQ(all.front().value, i - 10);
      all.pop_front();
    }
  }
  for (int i = 0; i < 100; ++i) {
    all.push_front(-i);
    all.pop_back();
  }
  CHECK_EQ(all.size(), 10U);
  CHECK_EQ(all.back().value, -90);
}

// Nines between the numbers from 1 to 20.
HEADSTART_CONSTEXPR20 void check_nines(const hs::deque<large> &all, int place,
                                       int count) {
  CHECK_EQ(all.size(), static_cast<hs::size_t>(20 + count));
  int number = 0;
  int i = 0;
  for (const large &one : all) {
    const bool is_new = i >= place && i < place + count;
    number += is_new ? 0 : 1;
    CHECK_EQ(one.value, is_new ? 99 : number);
    ++i;
  }
}
CONSTEXPR_20_TEST(deque, inserts_anywhere) {
  for (const int count : {0, 1, 3, 8, 20}) {
    for (int place = 0; place <= 20; ++place) {
      hs::deque<large> all = numbers(1, 20);
      const auto at =
          all.insert(all.begin() + place, static_cast<hs::size_t>(count), 99);
      CHECK(at == all.begin() + place);
      check_nines(all, place, count);
    }
  }
}
CONSTEXPR_20_TEST(deque, inserts_one) {
  for (int place = 0; place <= 20; ++place) {
    hs::deque<large> all = numbers(1, 20);
    const auto at = all.emplace(all.begin() + place, 99);
    CHECK(at == all.begin() + place);
    check_nines(all, place, 1);
  }
}
/// Takes the elements from one number to another one away from 20.
static HEADSTART_CONSTEXPR20 void takes_away(int first, int last) {
  hs::deque<large> all = numbers(1, 20);
  const auto at = all.erase(all.begin() + first, all.begin() + last);
  CHECK(at == all.begin() + first);
  CHECK_EQ(all.size(), static_cast<hs::size_t>(20 - (last - first)));
  int number = 0;
  for (const large &one : all) {
    number += number == first ? last - first + 1 : 1;
    CHECK_EQ(one.value, number);
  }
}
CONSTEXPR_20_TEST(deque, takes_away_anywhere) {
  for (int first = 0; first <= 20; ++first) {
    for (int last = first; last <= 20; last += last < 18 ? 3 : 1) {
      takes_away(first, last);
    }
  }
}

CONSTEXPR_20_TEST(deque, inserts_and_takes_away) {
  hs::deque<int> all{1, 5};
  const int seven = 7;
  // The place that a function gives, as a number.
  const auto number = [&](auto at) { return at - all.begin(); };
  CHECK_EQ(number(all.insert(all.begin() + 1, 2)), 1);
  CHECK_EQ(number(all.insert(all.begin() + 2, {3, 4})), 2);
  CHECK_EQ(number(all.insert(all.end(), seven)), 5);
  CHECK_EQ(number(all.insert(all.begin(), 2, 0)), 0);
  CHECK_EQ(number(all.insert(all.end(), 2, 8)), 8);
  CHECK(all == hs::deque<int>{0, 0, 1, 2, 3, 4, 5, 7, 8, 8});
  CHECK_EQ(number(all.insert(all.begin() + 3, &seven, &seven)), 3);
  CHECK_EQ(number(all.erase(all.begin())), 0);
  CHECK_EQ(number(all.erase(all.end() - 1)), 8);
  CHECK_EQ(hs::erase(all, 5), 1U);
  CHECK_EQ(hs::erase_if(all, [](int i) { return i > 3; }), 3U);
  CHECK(all == hs::deque<int>{0, 1, 2, 3});
  all.clear();
  CHECK(all.empty());
  all.clear();
  all.push_front(1);
  CHECK(all == hs::deque<int>{1});
}

CONSTEXPR_20_TEST(deque, changes_its_size) {
  hs::deque<large> all = numbers(1, 3);
  all.resize(5);
  CHECK(all == hs::deque<large>{1, 2, 3, 0, 0});
  all.resize(6, 4);
  CHECK(all == hs::deque<large>{1, 2, 3, 0, 0, 4});
  all.resize(30, 5);
  CHECK_EQ(all[6].value + all[29].value, 10);
  all.resize(2);
  CHECK(all == hs::deque<large>{1, 2});
  all.resize(1, 9);
  CHECK(all == hs::deque<large>{1});
  all.resize(1);
  CHECK(all == hs::deque<large>{1});
}

CONSTEXPR_20_TEST(deque, takes_other_elements) {
  const int row[] = {5, 6, 7, 8, 9};
  hs::deque<large> all = numbers(1, 3);
  all.assign(row, row + 2);
  CHECK(all == hs::deque<large>{5, 6});
  all.assign(row, row + 5);
  CHECK(all == hs::deque<large>{5, 6, 7, 8, 9});
  all.assign(2, 4);
  CHECK(all == hs::deque<large>{4, 4});
  all.assign(30, 1);
  CHECK(all == hs::deque<large>(30, 1));
  all.assign({3, 2, 1});
  CHECK(all == hs::deque<large>{3, 2, 1});
  all.assign(20, 8);
  CHECK(all == hs::deque<large>(20, 8));
  const hs::deque<large> other = numbers(1, 19);
  all.assign(other.begin() + 1, other.end());
  CHECK(all == numbers(2, 19));
}

CONSTEXPR_20_TEST(deque, takes_ranges) {
  const short row[] = {5, 6, 7};
  hs::deque<int> all{1};
  all.append_range(row);
  CHECK(all == hs::deque<int>{1, 5, 6, 7});
  const auto at = all.insert_range(all.begin() + 1, row);
  CHECK(at == all.begin() + 1);
  CHECK(all == hs::deque<int>{1, 5, 6, 7, 5, 6, 7});
  all.assign_range(row);
  all.prepend_range(row);
  CHECK(all == hs::deque<int>{5, 6, 7, 5, 6, 7});
}

// Its own elements are arguments like others, although they may have to move.
CONSTEXPR_20_TEST(deque, takes_its_own_elements) {
  using row = hs::deque<int>;
  hs::deque<row> all{{1}, {2}, {3}};
  all.push_back(all[0]);
  all.emplace_front(all[1]);
  all.insert(all.begin() + 1, all[2]);
  all.insert(all.begin() + 4, 2, all[4]);
  all.emplace(all.begin() + 1, all.back());
  CHECK(all == hs::deque<row>{{2}, {1}, {2}, {1}, {2}, {3}, {3}, {3}, {1}});
}

CONSTEXPR_20_TEST(deque, exchanges_all_elements) {
  hs::deque<int> a{1, 2};
  hs::deque<int> b{3};
  const int *const place = &a[0];
  a.swap(b);
  CHECK(&b[0] == place);
  swap(a, b);
  CHECK(&a[0] == place);
  hs::swap(a, b);
  CHECK(a == hs::deque<int>{3});
  CHECK(b == hs::deque<int>{1, 2});
  static_assert(noexcept(a.swap(b)));
  static_assert(noexcept(swap(a, b)));
}

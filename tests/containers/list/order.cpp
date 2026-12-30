// What a list does with the order of its elements.
#include "check.hpp"

#include <headstart/list.hpp>

namespace hs = headstart;

using ints = hs::list<int>;

/// The list is as long as it says, and right in both directions.
HEADSTART_CONSTEXPR20 bool is_whole(const ints &all) {
  hs::size_t forward = 0;
  long long sum = 0;
  for (const int i : all) {
    sum = sum * 3 + i;
    ++forward;
  }
  hs::size_t back = 0;
  long long power = 1;
  for (auto it = all.end(); it != all.begin();) {
    --it;
    sum -= power * *it;
    power *= 3;
    ++back;
  }
  return forward == all.size() && back == forward && sum == 0;
}

CONSTEXPR_20_TEST(list, sorts) {
  for (hs::size_t length = 0; length < 20; ++length) {
    ints all;
    unsigned number = 7;
    for (hs::size_t i = 0; i < length; ++i) {
      number = number * 1103515245U + 12345U;
      all.push_back(static_cast<int>(number / 65536U % 10U));
    }
    all.sort();
    CHECK(is_whole(all));
    int last = 0;
    for (const int i : all) {
      CHECK(last <= i);
      last = i;
    }
    all.sort([](int a, int b) { return b < a; });
    CHECK(is_whole(all));
    for (const int i : all) {
      CHECK(last >= i);
      last = i;
    }
  }
}

// Tens decide, ones tell which one was first.
CONSTEXPR_20_TEST(list, keeps_equal_elements_in_order) {
  const auto by_tens = [](int a, int b) { return a / 10 < b / 10; };
  ints all{31, 11, 32, 21, 12, 33, 22, 13, 23, 34};
  const int *const place = &all.front();
  all.sort(by_tens);
  CHECK(all == ints{11, 12, 13, 21, 22, 23, 31, 32, 33, 34});
  CHECK(&*--(--(--(--all.end()))) == place); // The nodes moved, not the values.
  ints more{14, 24, 25, 35, 41};
  all.merge(more, by_tens);
  CHECK(more.empty());
  CHECK(is_whole(all));
  CHECK(is_whole(more));
  CHECK(all ==
        ints{11, 12, 13, 14, 21, 22, 23, 24, 25, 31, 32, 33, 34, 35, 41});
}

CONSTEXPR_20_TEST(list, merges) {
  ints all;
  all.merge(ints{2, 4});
  all.merge(ints{1, 3, 5});
  all.merge(ints());
  CHECK(all == ints{1, 2, 3, 4, 5});
  all.merge(all);
  CHECK(all == ints{1, 2, 3, 4, 5});
  all.reverse();
  all.merge(ints{6, 0}, [](int a, int b) { return a > b; });
  CHECK(all == ints{6, 5, 4, 3, 2, 1, 0});
  CHECK(is_whole(all));
}

CONSTEXPR_20_TEST(list, takes_doubles_away) {
  ints all{1, 1, 2, 3, 3, 3, 1};
  CHECK_EQ(all.unique(), 3U);
  CHECK(all == ints{1, 2, 3, 1});
  CHECK_EQ(all.unique(), 0U);
  // Each is compared with the last one that stays.
  CHECK_EQ(all.unique([](int a, int b) { return b - a == 1; }), 1U);
  CHECK(all == ints{1, 3, 1});
  CHECK(is_whole(all));
  CHECK_EQ(ints().unique(), 0U);
}

CONSTEXPR_20_TEST(list, takes_values_away) {
  ints all{1, 2, 1, 3, 1};
  CHECK_EQ(all.remove(1), 3U);
  CHECK_EQ(all.remove(1), 0U);
  CHECK(all == ints{2, 3});
  CHECK_EQ(all.remove_if([](int i) { return i < 5; }), 2U);
  CHECK(all.empty());
  CHECK(is_whole(all));
}

CONSTEXPR_20_TEST(list, turns_round) {
  ints all;
  all.reverse();
  CHECK(all.empty());
  all = {1, 2, 3};
  const int *const place = &all.front();
  all.reverse();
  CHECK(all == ints{3, 2, 1});
  CHECK(&all.back() == place);
  CHECK(is_whole(all));
  static_assert(noexcept(all.reverse()));
}

CONSTEXPR_20_TEST(list, takes_elements_of_another_one) {
  ints all{1, 2};
  ints other{3, 4, 5, 6};
  const int *const place = &other.front();
  all.splice(all.end(), other, other.begin());
  CHECK(&all.back() == place);
  CHECK(all == ints{1, 2, 3});
  CHECK(other == ints{4, 5, 6});
  all.splice(all.begin(), other, ++other.begin(), other.end());
  CHECK(all == ints{5, 6, 1, 2, 3});
  CHECK(other == ints{4});
  CHECK(is_whole(all));
  CHECK(is_whole(other));
  all.splice(++all.begin(), other);
  CHECK(all == ints{5, 4, 6, 1, 2, 3});
  CHECK(other.empty());
  CHECK(is_whole(all));
  CHECK(is_whole(other));
  all.splice(all.end(), other);
  all.splice(all.end(), ints{7, 8});
  ints more{9, 10, 11};
  all.splice(all.begin(), static_cast<ints &&>(more), more.begin());
  all.splice(all.end(), static_cast<ints &&>(more), more.begin(), more.end());
  CHECK(all == ints{9, 5, 4, 6, 1, 2, 3, 7, 8, 10, 11});
  CHECK(is_whole(all));
}

/// Moves one of four elements to the place in front of another one.
HEADSTART_CONSTEXPR20 void moves_within(int from, int to) {
  ints all{0, 1, 2, 3};
  auto one = all.begin();
  auto where = all.begin();
  for (int i = 0; i < from; ++i) {
    ++one;
  }
  for (int i = 0; i < to; ++i) {
    ++where;
  }
  all.splice(where, all, one);
  CHECK(is_whole(all));
  CHECK_EQ(*one, from);
  ints expected;
  for (int i = 0; i < 5; ++i) {
    if (i == to) {
      expected.push_back(from);
    }
    if (i != from && i < 4) {
      expected.push_back(i);
    }
  }
  CHECK(all == expected);
}
// Every element of a list to every place of the same list.
CONSTEXPR_20_TEST(list, takes_its_own_elements_elsewhere) {
  for (int from = 0; from < 4; ++from) {
    for (int to = 0; to < 5; ++to) {
      moves_within(from, to);
    }
  }
}

CONSTEXPR_20_TEST(list, takes_a_row_of_its_own_elsewhere) {
  ints all{0, 1, 2, 3, 4};
  const auto first = ++all.begin();
  const auto last = ++(++(++all.begin()));
  all.splice(all.end(), all, first, last);
  CHECK(all == ints{0, 3, 4, 1, 2});
  all.splice(all.begin(), all, first, all.end());
  CHECK(all == ints{1, 2, 0, 3, 4});
  all.splice(all.end(), all, all.begin(), all.end());
  CHECK(all == ints{1, 2, 0, 3, 4});
  CHECK(is_whole(all));
}

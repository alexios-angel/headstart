// What a list does with the order of its elements.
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

HEADSTART_CONSTEXPR20 void sorts(int length) {
  ints all;
  unsigned number = 7;
  int sum = 0;
  for (int i = 0; i < length; ++i) {
    number = number * 1103515245U + 12345U;
    all.push_front(static_cast<int>(number / 65536U % 10U));
    sum += all.front();
  }
  const auto is_sorted = [&](auto less) {
    int left = sum;
    int count = 0;
    for (auto last = all.begin(), it = last; it != all.end(); last = it++) {
      CHECK(!less(*it, *last));
      left -= *it;
      ++count;
    }
    CHECK_EQ(left, 0);
    CHECK_EQ(count, length);
  };
  all.sort();
  is_sorted([](int a, int b) { return a < b; });
  const auto backwards = [](int a, int b) { return b < a; };
  all.sort(backwards);
  is_sorted(backwards);
  all.sort(backwards);
  is_sorted(backwards);
}
CONSTEXPR_20_TEST(forward_list, sorts) {
  for (int length = 0; length < 20; ++length) {
    sorts(length);
  }
}

/// Sorts a list of 64 elements and gives the number of comparisons.
HEADSTART_CONSTEXPR20 int comparisons(int (*element)(int number)) {
  ints all;
  for (int i = 64; i > 0; --i) {
    all.push_front(element(i));
  }
  int count = 0;
  all.sort([&](int a, int b) {
    ++count;
    return a < b;
  });
  int length = 0;
  for (auto last = all.begin(), it = last; it != all.end(); last = it++) {
    CHECK(*last <= *it);
    ++length;
  }
  CHECK_EQ(length, 64);
  return count;
}
CONSTEXPR_20_TEST(forward_list, compares_little_of_what_is_in_order) {
  CHECK(comparisons([](int i) { return i; }) < 128);
  CHECK(comparisons([](int i) { return -i; }) < 128);
  CHECK(comparisons([](int /*i*/) { return 7; }) < 128);
}

// Tens decide, ones tell which one was first.
CONSTEXPR_20_TEST(forward_list, keeps_equal_elements_in_order) {
  const auto by_tens = [](int a, int b) { return a / 10 < b / 10; };
  ints all{31, 11, 32, 21, 12, 33, 22, 13, 23, 34};
  const int *const place = &all.front();
  all.sort(by_tens);
  CHECK(all == ints{11, 12, 13, 21, 22, 23, 31, 32, 33, 34});
  CHECK(&*at(all, 6) == place); // The nodes moved, not the values.
  // Here the second half comes first, but for its last element.
  ints halves{20, 31, 32, 33, 34, 11, 12, 13, 14, 21};
  halves.sort(by_tens);
  CHECK(halves == ints{11, 12, 13, 14, 20, 21, 31, 32, 33, 34});
  ints more{14, 24, 25, 35, 41};
  all.merge(more, by_tens);
  CHECK(more.empty());
  CHECK(all ==
        ints{11, 12, 13, 14, 21, 22, 23, 24, 25, 31, 32, 33, 34, 35, 41});
}

CONSTEXPR_20_TEST(forward_list, merges) {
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
}

CONSTEXPR_20_TEST(forward_list, takes_doubles_away) {
  ints all{1, 1, 2, 3, 3, 3, 1};
  CHECK_EQ(all.unique(), 3U);
  CHECK(all == ints{1, 2, 3, 1});
  CHECK_EQ(all.unique(), 0U);
  // Each is compared with the last one that stays.
  CHECK_EQ(all.unique([](int a, int b) { return b - a == 1; }), 1U);
  CHECK(all == ints{1, 3, 1});
  CHECK_EQ(ints().unique(), 0U);
}

CONSTEXPR_20_TEST(forward_list, takes_values_away) {
  ints all{1, 2, 1, 3, 1};
  CHECK_EQ(all.remove(1), 3U);
  CHECK_EQ(all.remove(1), 0U);
  CHECK(all == ints{2, 3});
  CHECK_EQ(all.remove_if([](int i) { return i < 5; }), 2U);
  CHECK(all.empty());
}

CONSTEXPR_20_TEST(forward_list, turns_round) {
  ints all;
  all.reverse();
  CHECK(all.empty());
  all = {1, 2, 3};
  const int *const place = &all.front();
  all.reverse();
  CHECK(all == ints{3, 2, 1});
  CHECK(&*at(all, 2) == place);
  static_assert(noexcept(all.reverse()));
}

CONSTEXPR_20_TEST(forward_list, takes_elements_of_another_one) {
  ints all{1, 2};
  ints other{3, 4, 5, 6, 7};
  const int *const place = &other.front();
  all.splice_after(at(all, 1), other, other.before_begin());
  CHECK(&*at(all, 2) == place);
  CHECK(all == ints{1, 2, 3});
  CHECK(other == ints{4, 5, 6, 7});
  all.splice_after(at(all, 0), other, other.begin(), at(other, 3));
  CHECK(all == ints{1, 5, 6, 2, 3});
  CHECK(other == ints{4, 7});
  all.splice_after(at(all, 1), other);
  CHECK(all == ints{1, 5, 4, 7, 6, 2, 3});
  CHECK(other.empty());
  all.splice_after(at(all, 6), other);
  all.splice_after(at(all, 6), ints{8, 9});
  CHECK(all == ints{1, 5, 4, 7, 6, 2, 3, 8, 9});
  ints more{10, 11, 12};
  all.splice_after(all.before_begin(), static_cast<ints &&>(more),
                   more.before_begin());
  all.splice_after(at(all, 9), static_cast<ints &&>(more), more.before_begin(),
                   more.end());
  CHECK(all == ints{10, 1, 5, 4, 7, 6, 2, 3, 8, 9, 11, 12});
  CHECK(more.empty()); // NOLINT(bugprone-use-after-move)
}

/// Moves the elements between two places of a list of five to the place behind
/// another one, which isn't one of them.
HEADSTART_CONSTEXPR20 void moves_within(int before, int last, int where) {
  ints all{0, 1, 2, 3, 4};
  all.splice_after(at(all, where), all, at(all, before), at(all, last));
  const auto moves = [&](int i) { return i > before && i < last; };
  auto place = all.begin();
  for (int i = -1; i < 5; ++i) {
    if (i >= 0 && !moves(i)) {
      CHECK_EQ(*place++, i);
    }
    for (int j = i == where ? before + 1 : last; j < last; ++j) {
      CHECK_EQ(*place++, j);
    }
  }
  CHECK(place == all.end());
}
HEADSTART_CONSTEXPR20 void moves_everywhere(int before, int last) {
  for (int where = -1; where < 5; ++where) {
    if (where <= before || where >= last) {
      moves_within(before, last, where);
    }
  }
}
// Every row of elements to every place of the same list.
CONSTEXPR_20_TEST(forward_list, takes_a_row_of_its_own_elsewhere) {
  for (int before = -1; before < 5; ++before) {
    for (int last = before; last <= 5; ++last) {
      moves_everywhere(before, last);
    }
  }
}
// Every element, also to the places where nothing changes.
CONSTEXPR_20_TEST(forward_list, takes_its_own_elements_elsewhere) {
  ints all{0, 1, 2, 3};
  all.splice_after(all.begin(), all, all.begin());
  all.splice_after(at(all, 1), all, all.begin());
  CHECK(all == ints{0, 1, 2, 3});
  all.splice_after(at(all, 3), all, all.before_begin());
  CHECK(all == ints{1, 2, 3, 0});
  all.splice_after(all.before_begin(), all, at(all, 2));
  CHECK(all == ints{0, 1, 2, 3});
}

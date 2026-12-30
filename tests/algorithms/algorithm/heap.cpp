// make_heap, push_heap, pop_heap, is_heap and is_heap_until.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/functional.hpp>

#include <algorithm>
#include <memory>
#include <vector>

namespace hs = headstart;
using kinds::careful;
using kinds::level;
using kinds::place;

namespace {
/// Room for the largest heap of these tests, and one element that has to stay.
template <class T> struct room {
  T row[41] = {};
  constexpr room(int size, int values) {
    kinds::dice dice;
    for (int i = 0; i < size; ++i) {
      row[i] = T(dice.below(values));
    }
    row[size] = T(-7);
  }
};

/// Takes the elements out of a heap, one after the other, largest first.
template <class It, class Compare>
constexpr void take_out(It first, int size, Compare less) {
  const auto *const row = place(first);
  for (int left = size; left > 0; --left) {
    CHECK(hs::is_heap(first, first + left, less));
    const auto largest = *row;
    hs::pop_heap(first, first + left, less);
    CHECK(row[left - 1] == largest);
    CHECK(left == size || !hs::detail::truth(less(row[left], largest)));
  }
}
template <class T, class Make, class Compare>
constexpr void check_size(Make it, int size, Compare less) {
  room<T> mine(size, 12);
  const room<T> before = mine;
  const auto first = it(mine.row);
  hs::make_heap(first, first + size, less);
  take_out(first, size, less);
  CHECK(kinds::has_all_of(mine.row, before.row, size));
  // They are in order now, which is as bad for a heap as it gets.
  for (int count = 1; count <= size; ++count) {
    hs::push_heap(first, first + count, less);
    CHECK(hs::is_heap(first, first + count, less));
  }
  CHECK(kinds::has_all_of(mine.row, before.row, size));
  CHECK(mine.row[size] == T(-7));
}
struct less_answer {
  constexpr kinds::answer operator()(const careful &a, const careful &b) const {
    return {a.value < b.value};
  }
};
struct backwards {
  constexpr bool operator()(int a, int b) const { return b < a; }
};
} // namespace

CONSTEXPR_TEST(algorithm, heaps_of_every_size) {
  for (int size = 0; size < 20; ++size) {
    check_size<int>(kinds::pointer_maker(), size, hs::less<int>());
    check_size<int>(kinds::pointer_maker(), size, backwards());
  }
}
CONSTEXPR_TEST(algorithm, heaps_with_all_kinds) {
  kinds::each<level::random_access>([](auto it) {
    check_size<int>(it, 17, hs::greater<>());
    check_size<careful>(it, 16, less_answer());
  });
}
TEST(algorithm, heaps_with_many_levels) { // Too many steps for a constant.
  for (int size = 20; size <= 40; ++size) {
    check_size<int>(kinds::pointer_maker(), size, hs::less<>());
    check_size<int>(kinds::pointer_maker(), size, hs::greater<int>());
    check_size<careful>(kinds::pointer_maker(), size, less_answer());
    check_size<short>(kinds::pointer_maker(), size, hs::less<short>());
  }
}

CONSTEXPR_TEST(algorithm, heaps_without_a_comparison) {
  int row[] = {3, 1, 4, 1, 5, 9, 2, 6};
  hs::make_heap(row, row + 8);
  CHECK_EQ(row[0], 9);
  CHECK(hs::is_heap(row, row + 8));
  hs::pop_heap(row, row + 8);
  CHECK_EQ(row[0], 6);
  CHECK_EQ(row[7], 9);
  CHECK(hs::is_heap(row, row + 7));
  row[7] = 7;
  hs::push_heap(row, row + 8);
  CHECK_EQ(row[0], 7);
}

CONSTEXPR_TEST(algorithm, finds_the_end_of_a_heap) {
  kinds::each<level::random_access>([](auto it) {
    for (int wrong = 1; wrong < 8; ++wrong) {
      int row[] = {9, 8, 7, 6, 5, 4, 3, 2};
      row[wrong] = 10;
      CHECK(place(hs::is_heap_until(it(row), it(row + 8))) == row + wrong);
      CHECK(!hs::is_heap(it(row), it(row + 8)));
      CHECK(hs::is_heap(it(row), it(row + wrong)));
    }
    const int equal[] = {5, 5, 5, 5};
    CHECK(place(hs::is_heap_until(it(equal), it(equal + 4))) == equal + 4);
    CHECK(hs::is_heap(it(equal), it(equal)));
    const int up[] = {1, 2, 3};
    CHECK(hs::is_heap(it(up), it(up + 3), backwards()));
  });
}

namespace {
/// Counts how often it is asked.
struct counting {
  int *count;
  constexpr bool operator()(int a, int b) const {
    ++*count;
    return a < b;
  }
};
int count_push(int *row, int size) {
  int count = 0;
  hs::push_heap(row, row + size, counting{&count});
  return count;
}
int count_pop(int *row, int size) {
  int count = 0;
  hs::pop_heap(row, row + size, counting{&count});
  return count;
}
int count_make(int *row, int size) {
  int count = 0;
  hs::make_heap(row, row + size, counting{&count});
  return count;
}
} // namespace

// How many are allowed is in the standard. Counting them needs no constant.
TEST(algorithm, heaps_ask_as_seldom_as_they_have_to) {
  kinds::dice dice;
  int levels = 0;
  for (int size = 1; size <= 300; ++size) {
    levels += (1 << (levels + 1)) <= size ? 1 : 0;
    std::vector<int> row(static_cast<std::size_t>(size));
    for (int &x : row) {
      x = dice.below(1000);
    }
    CHECK(count_make(row.data(), size) <= 3 * size);
    CHECK(count_pop(row.data(), size) <= 2 * levels);
    CHECK(count_push(row.data(), size) <= levels);
    CHECK(std::is_heap(row.begin(), row.end()));
  }
}

TEST(algorithm, heaps_of_elements_that_only_move) { // unique_ptr of std.
  std::vector<std::unique_ptr<int>> row;
  const auto less = [](const std::unique_ptr<int> &a,
                       const std::unique_ptr<int> &b) { return *a < *b; };
  for (const int x : {3, 1, 4, 1, 5, 9, 2, 6, 5}) {
    row.push_back(std::make_unique<int>(x));
    hs::push_heap(row.begin(), row.end(), less);
  }
  for (const int x : {9, 6, 5, 5, 4, 3, 2, 1, 1}) {
    hs::pop_heap(row.begin(), row.end(), less);
    CHECK_EQ(*row.back(), x);
    row.pop_back();
  }
}

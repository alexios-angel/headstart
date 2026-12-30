// nth_element, partial_sort and partial_sort_copy.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/functional.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace hs = headstart;
using kinds::careful;
using kinds::level;
using kinds::place;

namespace {
struct less_answer {
  constexpr kinds::answer operator()(const careful &a, const careful &b) const {
    return {a.value < b.value};
  }
};
constexpr int size = 26;
/// Numbers in no order, and in the order that they should have.
struct numbers {
  careful row[size] = {};
  careful sorted[size] = {};
  constexpr numbers(int seed, int count, int below) {
    kinds::dice dice;
    for (; seed > 0; --seed) {
      dice.below(2);
    }
    for (int i = 0; i < count; ++i) {
      row[i] = careful(dice.below(below));
      int at = i;
      for (; at > 0 && row[i].value < sorted[at - 1].value; --at) {
        sorted[at] = sorted[at - 1];
      }
      sorted[at] = row[i];
    }
  }
};
template <class Make>
constexpr void check_select(Make it, int nth, int count, int below) {
  numbers all(nth, count, below);
  careful *const row = all.row;
  hs::nth_element(it(row + 0), it(row + nth), it(row + count), less_answer());
  CHECK(kinds::has_all_of(all.row, all.sorted, size));
  if (nth == count) {
    return;
  }
  CHECK(row[nth] == all.sorted[nth]);
  for (int i = 0; i < count; ++i) {
    CHECK(i < nth ? row[i].value <= row[nth].value
                  : row[i].value >= row[nth].value);
  }
}
template <class Make>
constexpr void check_partial_sort(Make it, int middle, int count) {
  numbers all(middle, count, 12);
  careful *const row = all.row;
  careful copy[size] = {};
  const auto end =
      hs::partial_sort_copy(it(row + 0), it(row + count), it(copy + 0),
                            it(copy + middle), less_answer());
  const int copied = middle < count ? middle : count;
  CHECK(place(end) == copy + copied);
  for (int i = 0; i < size; ++i) {
    CHECK(copy[i] == (i < copied ? all.sorted[i] : careful()));
  }
  middle = copied;
  hs::partial_sort(it(row + 0), it(row + middle), it(row + count),
                   less_answer());
  CHECK(kinds::has_all_of(all.row, all.sorted, size));
  for (int i = 0; i < middle; ++i) {
    CHECK(row[i] == all.sorted[i]);
  }
}
} // namespace

CONSTEXPR_TEST(algorithm, selects_with_all_kinds) {
  kinds::each<level::random_access>([](auto it) {
    for (int nth = 0; nth <= size; nth += 5) {
      check_select(it, nth, size, 100);
      check_select(it, nth, size, 4);
    }
    for (int count = 0; count <= 3; ++count) {
      check_select(it, count / 2, count, 9);
    }
  });
}
CONSTEXPR_TEST(algorithm, sorts_a_part_with_all_kinds) {
  kinds::each<level::random_access>([](auto it) {
    for (const int middle : {0, 1, 4, 13, size}) {
      check_partial_sort(it, middle, size);
    }
    check_partial_sort(it, 0, 0);
    check_partial_sort(it, 5, 0);
    check_partial_sort(it, 5, 3);
    check_partial_sort(it, 1, 1);
  });
}
CONSTEXPR_TEST(algorithm, copies_the_smallest_of_any_kind) {
  // Reading only needs an iterator that goes on.
  kinds::each<level::input>([](auto it) {
    const int row[] = {5, 2, 8, 1, 9, 3};
    long copy[4] = {};
    CHECK(hs::partial_sort_copy(it(row + 0), it(row + 6), copy, copy + 3) ==
          copy + 3);
    CHECK(kinds::holds(copy, {1, 2, 3, 0}));
  });
}
CONSTEXPR_TEST(algorithm, selects_in_another_order) {
  int row[] = {5, 2, 8, 1, 9, 3};
  hs::nth_element(row, row + 1, row + 6, hs::greater<>());
  CHECK_EQ(row[1], 8);
  hs::nth_element(row, row + 1, row + 6);
  CHECK_EQ(row[1], 2);
  hs::partial_sort(row, row + 2, row + 6, hs::greater<>());
  CHECK(row[0] == 9 && row[1] == 8);
  hs::partial_sort(row, row + 2, row + 6);
  CHECK(row[0] == 1 && row[1] == 2);
}

namespace {
/// Selects from many elements at many places, and compares with a sorted row.
template <class Make> void select_from_many(Make make, int count, int below) {
  kinds::dice dice;
  std::vector<decltype(make(0))> given;
  for (int i = 0; i < count; ++i) {
    given.push_back(make(dice.below(below)));
  }
  auto sorted = given;
  std::sort(sorted.begin(), sorted.end());
  for (int nth = 0; nth < count; nth += 1 + count / 7) {
    auto row = given;
    hs::nth_element(row.begin(), row.begin() + nth, row.end());
    CHECK(row[static_cast<std::size_t>(nth)] ==
          sorted[static_cast<std::size_t>(nth)]);
    CHECK(*std::max_element(row.begin(), row.begin() + nth + 1) ==
          row[static_cast<std::size_t>(nth)]);
    CHECK(*std::min_element(row.begin() + nth, row.end()) ==
          row[static_cast<std::size_t>(nth)]);
    row = given;
    hs::partial_sort(row.begin(), row.begin() + nth, row.end());
    CHECK(std::equal(row.begin(), row.begin() + nth, sorted.begin()));
  }
}
} // namespace

TEST(algorithm, selects_from_many) { // Too many steps for a constant.
  for (const int count : {30, 200, 5000}) {
    for (const int below : {3, 100, 1000000}) {
      select_from_many([](int x) { return x; }, count, below);
      select_from_many([](int x) { return x / 8.0; }, count, below);
      select_from_many([](int x) { return std::to_string(x); }, count, below);
      select_from_many([](int x) { return std::pair<int, int>(x / 9, x); },
                       count, below);
    }
  }
}
TEST(algorithm, selects_what_only_moves) { // unique_ptr of std.
  std::vector<std::unique_ptr<int>> row;
  for (int i = 0; i < 300; ++i) {
    row.push_back(std::make_unique<int>(i * 317 % 300));
  }
  const auto less = [](const auto &a, const auto &b) { return *a < *b; };
  hs::nth_element(row.begin(), row.begin() + 77, row.end(), less);
  CHECK_EQ(*row[77], 77);
  hs::partial_sort(row.begin(), row.begin() + 20, row.end(), less);
  CHECK_EQ(*row[0], 0);
  CHECK_EQ(*row[19], 19);
}

// adjacent_find, is_sorted, is_sorted_until, unique and unique_copy.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace hs = headstart;
using kinds::careful;
using kinds::level;

CONSTEXPR_TEST(algorithm, finds_equal_neighbors) {
  kinds::each<level::forward>([](auto it) {
    int row[] = {1, 2, 2, 3, 3, 3};
    const auto find = [&](int from, int to) {
      return kinds::place(hs::adjacent_find(it(row + from), it(row + to))) -
             row;
    };
    CHECK_EQ(find(0, 6), 1);
    CHECK_EQ(find(2, 6), 3);
    CHECK_EQ(find(0, 2), 2);
    CHECK_EQ(find(4, 6), 4);
    CHECK_EQ(find(5, 6), 6);
    CHECK_EQ(find(6, 6), 6);
    const auto rises = [](int a, int b) { return kinds::answer{a + 1 == b}; };
    CHECK(kinds::place(hs::adjacent_find(it(row + 1), it(row + 6), rises)) ==
          row + 2);
  });
}
CONSTEXPR_TEST(algorithm, asks_for_the_order) {
  kinds::each<level::forward>([](auto it) {
    int row[] = {1, 2, 2, 5, 4, 6};
    CHECK(!hs::is_sorted(it(row + 0), it(row + 6)));
    CHECK(hs::is_sorted(it(row + 0), it(row + 4)));
    CHECK(hs::is_sorted(it(row + 4), it(row + 6)));
    CHECK(hs::is_sorted(it(row + 4), it(row + 5)));
    CHECK(hs::is_sorted(it(row + 4), it(row + 4)));
    CHECK(kinds::place(hs::is_sorted_until(it(row + 0), it(row + 6))) ==
          row + 4);
    CHECK(kinds::place(hs::is_sorted_until(it(row + 0), it(row + 4))) ==
          row + 4);
    CHECK(kinds::place(hs::is_sorted_until(it(row + 3), it(row + 3))) ==
          row + 3);
    const auto greater = [](int a, int b) { return kinds::answer{a > b}; };
    CHECK(kinds::place(hs::is_sorted_until(it(row + 1), it(row + 6),
                                           greater)) == row + 3);
    CHECK(hs::is_sorted(it(row + 3), it(row + 5), greater));
  });
}
CONSTEXPR_TEST(algorithm, leaves_one_of_equal_neighbors) {
  kinds::each<level::forward>([](auto it) {
    careful row[] = {{1}, {1}, {2}, {3}, {3}, {3}, {1}, {1}};
    CHECK(kinds::place(hs::unique(it(row + 0), it(row + 8))) == row + 4);
    for (int i = 0; i < 4; ++i) {
      CHECK_EQ(row[i].value, i == 3 ? 1 : i + 1);
    }
    CHECK(kinds::place(hs::unique(it(row + 0), it(row + 3))) == row + 3);
    CHECK(kinds::place(hs::unique(it(row + 0), it(row + 0))) == row);
    int numbers[] = {1, 3, 5, 6, 8, 9, 10};
    const auto are_alike = [](int a, int b) {
      return kinds::answer{a % 2 == b % 2};
    };
    CHECK(kinds::place(hs::unique(it(numbers + 0), it(numbers + 7),
                                  are_alike)) == numbers + 4);
    CHECK(numbers[0] == 1 && numbers[1] == 6 && numbers[2] == 9);
    CHECK_EQ(numbers[3], 10);
  });
}

namespace {
template <class In, class Out> constexpr void copy_changes(In it, Out out) {
  const int row[] = {1, 1, 2, 3, 3, 3, 1};
  int copy[5] = {};
  CHECK(kinds::place(hs::unique_copy(it(row + 0), it(row + 7),
                                     out(copy + 0))) == copy + 4);
  CHECK(kinds::holds(copy, {1, 2, 3, 1, 0}));
  CHECK(kinds::place(
            hs::unique_copy(it(row + 0), it(row + 0), out(copy + 0))) == copy);
  long wide[3] = {};
  const auto are_alike = [](long a, long b) {
    return kinds::answer{a % 2 == b % 2};
  };
  CHECK(kinds::place(hs::unique_copy(it(row + 1), it(row + 7), out(wide + 0),
                                     are_alike)) == wide + 3);
  CHECK(kinds::holds(wide, {1, 2, 3}));
}
} // namespace

CONSTEXPR_TEST(algorithm, copies_one_of_equal_neighbors) {
  kinds::each<level::input>([](auto it) {
    copy_changes(it, kinds::pointer_maker());
    copy_changes(kinds::pointer_maker(), it);
    copy_changes(it, it);
  });
}
TEST(algorithm, leaves_neighbors_like_std) { // Too many for a constant.
  kinds::dice dice;
  for (int size = 0; size < 60; ++size) {
    std::vector<int> mine;
    std::vector<std::string> texts;
    for (int i = 0; i < size; ++i) {
      mine.push_back(dice.below(3));
      texts.push_back(std::to_string(mine.back()));
    }
    auto other = mine;
    auto other_texts = texts;
    mine.erase(hs::unique(mine.begin(), mine.end()), mine.end());
    other.erase(std::unique(other.begin(), other.end()), other.end());
    CHECK(mine == other);
    texts.erase(hs::unique(texts.begin(), texts.end()), texts.end());
    other_texts.erase(std::unique(other_texts.begin(), other_texts.end()),
                      other_texts.end());
    CHECK(texts == other_texts);
  }
}
TEST(algorithm, leaves_one_of_what_only_moves) { // unique_ptr of std.
  std::vector<std::unique_ptr<int>> row;
  for (const int i : {1, 1, 2, 2, 3}) {
    row.push_back(std::make_unique<int>(i));
  }
  row.erase(hs::unique(row.begin(), row.end(),
                       [](const auto &a, const auto &b) { return *a == *b; }),
            row.end());
  CHECK_EQ(row.size(), 3U);
  CHECK(*row[0] == 1 && *row[1] == 2 && *row[2] == 3);
}

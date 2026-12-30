// lower_bound, upper_bound, equal_range and binary_search.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>

#include <algorithm>
#include <list>
#include <string>
#include <vector>

namespace hs = headstart;
using kinds::level;
using kinds::place;

namespace {
/// Searches for a value in each way, and counts what the answers have to be.
template <class Make>
constexpr void check_value(Make it, const int (&row)[6], int value) {
  int less = 0;
  int equal = 0;
  for (const int x : row) {
    less += x < value ? 1 : 0;
    equal += x == value ? 1 : 0;
  }
  const auto first = it(row);
  const auto last = it(row + 6);
  CHECK(place(hs::lower_bound(first, last, value)) == row + less);
  CHECK(place(hs::upper_bound(first, last, value)) == row + less + equal);
  const auto range = hs::equal_range(first, last, value);
  CHECK(place(range.first) == row + less);
  CHECK(place(range.second) == row + less + equal);
  CHECK_EQ(hs::binary_search(first, last, value), equal != 0);
}
} // namespace

CONSTEXPR_TEST(algorithm, searches_in_order_with_all_kinds) {
  kinds::each<level::forward>([](auto it) {
    const int row[] = {1, 3, 3, 3, 5, 7};
    for (int value = 0; value <= 8; ++value) {
      check_value(it, row, value);
    }
    CHECK(place(hs::lower_bound(it(row), it(row), 3)) == row);
    CHECK(place(hs::equal_range(it(row), it(row), 3).second) == row);
    CHECK(!hs::binary_search(it(row), it(row), 3));
  });
}

namespace {
struct person {
  int age;
  char letter;
};
/// Compares a person with an age, and never two persons or two ages.
struct by_age {
  constexpr kinds::answer operator()(const person &a, int age) const {
    return {a.age > age};
  }
  constexpr kinds::answer operator()(int age, const person &a) const {
    return {age > a.age};
  }
};
constexpr person people[] = {{50, 'a'}, {40, 'b'}, {40, 'c'}, {30, 'd'}};
} // namespace

CONSTEXPR_TEST(algorithm, searches_with_an_order_for_two_types) {
  CHECK(hs::lower_bound(people, people + 4, 40, by_age()) == people + 1);
  CHECK(hs::upper_bound(people, people + 4, 40, by_age()) == people + 3);
  CHECK(hs::equal_range(people, people + 4, 40, by_age()).first == people + 1);
  CHECK(hs::equal_range(people, people + 4, 40, by_age()).second == people + 3);
  CHECK(hs::binary_search(people, people + 4, 30, by_age()));
  CHECK(!hs::binary_search(people, people + 4, 35, by_age()));
}

namespace {
/// Looks for each number of a row, and counts the comparisons.
constexpr void check_comparisons(const int *row, int length) {
  int digits = 0;
  while (length >> digits != 0) {
    ++digits;
  }
  for (int at = 0; at <= length; ++at) {
    int asked = 0;
    const auto less = [&asked](int a, int b) {
      ++asked;
      return a < b;
    };
    CHECK(hs::lower_bound(row, row + length, 2 * at - 1, less) == row + at);
    CHECK(asked <= digits + 1);
    asked = 0;
    CHECK(hs::upper_bound(row, row + length, 2 * at - 1, less) == row + at);
    CHECK(asked <= digits + 1);
    asked = 0;
    CHECK(hs::equal_range(row, row + length, 2 * at, less).first == row + at);
    CHECK(asked <= 2 * digits + 1);
  }
}
} // namespace

CONSTEXPR_TEST(algorithm, asks_as_often_as_the_length_has_digits) {
  int row[40] = {};
  for (int i = 0; i < 40; ++i) {
    row[i] = 2 * i;
  }
  for (int length = 1; length <= 40; length += 3) {
    check_comparisons(row, length);
  }
}

// At run time only, as they need memory.
TEST(algorithm, searches_as_std_does) {
  kinds::dice dice;
  for (int round = 0; round < 500; ++round) {
    std::vector<int> row(static_cast<hs::size_t>(dice.below(200)));
    for (int &x : row) {
      x = dice.below(50);
    }
    std::sort(row.begin(), row.end());
    const int value = dice.below(52) - 1;
    CHECK(hs::lower_bound(row.begin(), row.end(), value) ==
          std::lower_bound(row.begin(), row.end(), value));
    CHECK(hs::upper_bound(row.begin(), row.end(), value) ==
          std::upper_bound(row.begin(), row.end(), value));
    CHECK(hs::equal_range(row.begin(), row.end(), value).second ==
          std::upper_bound(row.begin(), row.end(), value));
  }
  const std::list<std::string> words = {"one", "three", "two"};
  CHECK(*hs::lower_bound(words.begin(), words.end(), "three") == "three");
}

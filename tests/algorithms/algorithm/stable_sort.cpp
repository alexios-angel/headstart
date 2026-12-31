// stable_sort.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/cmath.hpp>
#include <headstart/functional.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace hs = headstart;
using kinds::level;

namespace {
/// Number i of `size` in one of several orders.
constexpr int number(int order, int i, int size, kinds::dice &dice) {
  switch (order) {
  case 0:
    return dice.below(1000);
  case 1:
    return dice.below(4);
  case 2:
    return i / 2;
  case 3:
    return size - i;
  case 4:
    return (size - i) / 2;
  case 5:
    return i < size / 2 ? i : i - size / 2;
  case 6:
    return i % 40 == 7 ? dice.below(size) : i;
  default:
    return 5;
  }
}
constexpr int orders = 8;

/// An element whose place in the beginning can be seen. The larger ones aren't
/// worth copying to and fro.
template <int Rest> struct card {
  int key;
  int place;
  int rest[Rest];
};
struct by_key {
  template <class T>
  constexpr kinds::answer operator()(const T &a, const T &b) const {
    return {a.key < b.key};
  }
};
/// Whether cards are in order, and equal ones in the order of their places.
template <class T> constexpr bool is_stable(const T *row, int size) {
  int places = 0;
  for (int i = 0; i < size; ++i) {
    places += row[i].place;
    if (i > 0 &&
        (row[i].key < row[i - 1].key ||
         (row[i].key == row[i - 1].key && row[i].place < row[i - 1].place))) {
      return false;
    }
  }
  return places == size * (size - 1) / 2;
}
template <class Card, class Make>
constexpr void sort_cards(Make it, int size, int order) {
  Card row[72] = {};
  kinds::dice dice;
  for (int i = 0; i < size; ++i) {
    row[i + 1].key = number(order, i, size, dice);
    row[i + 1].place = i;
  }
  row[0].key = -7;
  row[size + 1].key = -7;
  hs::stable_sort(it(row + 1), it(row + 1 + size), by_key());
  CHECK(is_stable(row + 1, size));
  CHECK(row[0].key == -7 && row[size + 1].key == -7);
}
} // namespace

CONSTEXPR_TEST(algorithm, sorts_stably_with_all_kinds) {
  kinds::each<level::random_access>([](auto it) {
    for (int order = 0; order < orders; ++order) {
      sort_cards<card<1>>(it, 2 + 3 * order, order);
    }
    sort_cards<card<20>>(it, 21, 1);
  });
}
CONSTEXPR_TEST(algorithm, sorts_numbers_stably) {
  int row[] = {3, 1, 4, 1, 5, 9, 2, 6, 5};
  hs::stable_sort(row, row + 9);
  CHECK(kinds::holds(row, {1, 1, 2, 3, 4, 5, 5, 6, 9}));
  hs::stable_sort(row, row + 9, hs::greater<>());
  CHECK(kinds::holds(row, {9, 6, 5, 5, 4, 3, 2, 1, 1}));
  hs::stable_sort(row, row);
  hs::stable_sort(row, row + 1);
}
CONSTEXPR_TEST(algorithm, sorts_both_zeros_stably) {
  // They are equal, but not the same.
  double row[] = {1, -0.0, 0.0, -1, 0.0, -0.0, 0.5, 0.0, -0.0, -0.5, 2, -2};
  hs::stable_sort(row, row + 12);
  CHECK(
      kinds::holds(row, {-2., -1., -0.5, 0., 0., 0., 0., 0., 0., 0.5, 1., 2.}));
  const bool is_negative[] = {true, false, false, true, false, true};
  for (int i = 0; i < 6; ++i) {
    CHECK_EQ(hs::signbit(row[i + 3]), is_negative[i]);
  }
}
TEST(algorithm, sorts_every_size_stably) { // Too many steps for a constant.
  for (int size = 0; size <= 70; ++size) {
    for (int order = 0; order < orders; ++order) {
      sort_cards<card<1>>(kinds::pointer_maker(), size, order);
      sort_cards<card<20>>(kinds::pointer_maker(), size, order);
      sort_cards<card<1>>(kinds::maker<hs::random_access_iterator_tag>(), size,
                          order);
    }
  }
}

namespace {
/// Lets std sort. Inside of another function GCC 13 and 14 take the memory of a
/// vector for something else, and warn of it.
template <class Row, class Compare>
[[gnu::noinline]] void let_std_sort(Row &row, Compare less) {
  std::stable_sort(row.begin(), row.end(), less);
}
/// Sorts elements as std does. `make` turns a number and its place into an
/// element.
template <class Make, class Compare>
void sort_beside_std(Make make, Compare less, int size, int order) {
  kinds::dice dice;
  std::vector<decltype(make(0, 0))> mine;
  for (int i = 0; i < size; ++i) {
    mine.push_back(make(number(order, i, size, dice), i));
  }
  auto other = mine;
  hs::stable_sort(mine.begin(), mine.end(), less);
  let_std_sort(other, less);
  CHECK(mine == other);
}
template <class Make, class Compare>
void compare_with_std(Make make, Compare less) {
  for (const int size : {100, 250, 1000, 1001, 5000}) {
    for (int order = 0; order < orders; ++order) {
      sort_beside_std(make, less, size, order);
    }
  }
}
/// Which zeros of a row are -0, from the first one to the last one.
template <class T> std::vector<bool> signs_of_zeros(const std::vector<T> &row) {
  std::vector<bool> signs;
  for (const T &value : row) {
    if (value == T(0)) {
      signs.push_back(__builtin_signbit(value) != 0);
    }
  }
  return signs;
}
/// Sorts numbers that are 0 or -0 now and then, which are equal. std isn't
/// asked, because libc++ always puts -0 first if there are many.
template <class T> void sort_zeros(int size) {
  kinds::dice dice;
  std::vector<T> row;
  for (int i = 0; i < size; ++i) {
    const T value = static_cast<T>(dice.below(9) - 4) / 4;
    row.push_back(dice.below(2) == 0 ? value : -value);
  }
  const std::vector<bool> signs = signs_of_zeros(row);
  hs::stable_sort(row.begin(), row.end());
  CHECK(std::is_sorted(row.begin(), row.end()));
  CHECK(signs_of_zeros(row) == signs);
  hs::stable_sort(row.begin(), row.end(), hs::greater<>());
  CHECK(std::is_sorted(row.begin(), row.end(), std::greater<>()));
  CHECK(signs_of_zeros(row) == signs);
}
} // namespace

TEST(algorithm, sorts_stably_like_std) { // Not in a constant, where std can't.
  const auto numbers = [](auto zero) {
    using number = decltype(zero);
    const auto make = [](int x, int /*place*/) {
      return static_cast<number>(x - 300);
    };
    compare_with_std(make, hs::less<>());
    compare_with_std(make, hs::greater<>());
  };
  numbers(0);
  numbers(0U);
  numbers(0LL);
  numbers(0ULL);
  numbers(short{0});
  numbers(static_cast<signed char>(0));
  numbers(false);
  numbers(0.0);
  numbers(0.0F);
  numbers(0.0L);
  compare_with_std(
      [](int x, int i) { return std::pair<int, int>(x, i); },
      [](const auto &a, const auto &b) { return a.first < b.first; });
  compare_with_std(
      [](int x, int i) {
        return std::pair<std::string, int>(std::to_string(x), i);
      },
      [](const auto &a, const auto &b) { return a.first < b.first; });
}
TEST(algorithm, sorts_many_zeros_stably) { // Too many for a constant.
  for (const int size : {300, 3000}) {
    sort_zeros<double>(size);
    sort_zeros<float>(size);
    sort_zeros<long double>(size);
  }
}
TEST(algorithm, sorts_wide_numbers_stably) { // Too many for a constant.
  // All of their bytes are different.
  kinds::dice dice;
  std::vector<long long> mine;
  std::vector<double> also;
  for (int i = 0; i < 4000; ++i) {
    long long wide = 0;
    for (int k = 0; k < 8; ++k) {
      wide =
          static_cast<long long>(static_cast<unsigned long long>(wide) * 256U +
                                 static_cast<unsigned>(dice.below(256)));
    }
    mine.push_back(wide);
    also.push_back(static_cast<double>(wide) / 1e9);
  }
  hs::stable_sort(mine.begin(), mine.end());
  CHECK(std::is_sorted(mine.begin(), mine.end()));
  hs::stable_sort(also.begin(), also.end());
  CHECK(std::is_sorted(also.begin(), also.end()));
}
TEST(algorithm, sorts_what_only_moves_stably) { // unique_ptr of std.
  std::vector<std::unique_ptr<int>> row;
  for (int i = 0; i < 500; ++i) {
    row.push_back(std::make_unique<int>(i * 317 % 500));
  }
  hs::stable_sort(row.begin(), row.end(),
                  [](const auto &a, const auto &b) { return *a < *b; });
  for (int i = 0; i < 500; ++i) {
    CHECK_EQ(*row[static_cast<std::size_t>(i)], i);
  }
}

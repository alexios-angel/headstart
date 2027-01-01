// sort and sort_heap.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/functional.hpp>

#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace hs = headstart;
using kinds::careful;
using kinds::level;

namespace {
/// Number i of `size` in a range that was in order, until somebody changed it.
constexpr int changed_number(int order, int i, int size, kinds::dice &dice) {
  const int half = size / 2;
  switch (order) {
  case 0:
    return i % 40 == 20 ? dice.below(size) : i;
  case 1:
    return i % 40 == 20 ? dice.below(size) : size - i;
  case 2: // New ones at the end.
    return i < size - (size / 16) ? i : dice.below(size);
  case 3: // A few that are too large in a row, and then more than a few.
    return i >= half && i < half + 5 ? size + i : i;
  case 4:
    return i >= half && i < half + 12 ? size + i : i;
  case 5: // The first ones are too large.
    return i < 4 ? size - i : i;
  case 6: // The first ones are too small for a range that goes down.
    return i < 4 ? i : size - i;
  default: // Too many changes.
    return i % 7 == 3 ? dice.below(size) : i;
  }
}
/// Number i of `size` in one of several orders.
constexpr int number(int order, int i, int size, kinds::dice &dice) {
  switch (order) {
  case 0:
    return dice.below(1000);
  case 1:
    return dice.below(3);
  case 2:
    return i;
  case 3:
    return size - i;
  case 4:
    return i < size / 2 ? i : size - i;
  case 5:
    return i % 7;
  case 6:
    return i == size - 1 ? -1 : i;
  case 7:
    return 5;
  default:
    return changed_number(order - 8, i, size, dice);
  }
}
constexpr int orders = 16;

struct less_answer {
  constexpr kinds::answer operator()(const careful &a, const careful &b) const {
    return {a.value < b.value};
  }
};

/// Sorts numbers in one order, between two elements that have to stay.
template <class T, class Make, class Compare>
constexpr void check_size(Make it, int size, int order, Compare less) {
  T row[64] = {};
  T before[64] = {};
  kinds::dice dice;
  for (int i = 0; i < size + 2; ++i) {
    row[i] = T(i == 0 || i == size + 1 ? 7 : number(order, i, size, dice));
    before[i] = row[i];
  }
  hs::sort(it(row + 1), it(row + 1 + size), less);
  CHECK(kinds::has_all_of(row, before, size + 2));
  CHECK(row[0] == T(7) && row[size + 1] == T(7));
  for (int i = 2; i <= size; ++i) {
    CHECK(!hs::detail::truth(less(row[i], row[i - 1])));
  }
}
} // namespace

CONSTEXPR_TEST(algorithm, sorts_a_few_in_every_order) {
  for (int size = 0; size <= 14; ++size) {
    check_size<int>(kinds::pointer_maker(), size, size % orders, hs::less<>());
    check_size<int>(kinds::pointer_maker(), size, 0, hs::greater<int>());
  }
}
CONSTEXPR_TEST(algorithm, leaves_strangers_behind) {
  // A constant is sorted another way, so this part is called by itself.
  hs::less<> less;
  int row[] = {0, 1, 2, 90, 3, 4, 5, 6, 7, 8, 9, 10, 2, 11, 12, 13};
  CHECK(hs::detail::leave_strangers_behind(row, row + 3, row + 16, less) ==
        row + 13);
  CHECK(row[14] + row[15] == 92);
  row[14] = 14;
  row[15] = 14;
  CHECK(kinds::holds(row,
                     {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 14}));
  int large[] = {99, 98, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14};
  CHECK(hs::detail::leave_strangers_behind(large, large, large + 16, less) ==
        large + 13);
  CHECK(large[14] + large[15] == 99 + 98);
  for (int i = 0; i < 14; ++i) {
    CHECK_EQ(large[i], i + 1);
  }
}
CONSTEXPR_TEST(algorithm, sees_whether_an_order_breaks_rarely) {
  hs::less<> less;
  bool goes_down = true;
  const int up[] = {9, 1, 2, 3, 4, 5, 6, 7, 8, 3};
  CHECK(hs::detail::breaks_rarely(up, up + 2, up + 10, goes_down, less));
  CHECK(!goes_down);
  const int down[] = {1, 9, 8, 7, 6, 5, 4, 3, 2, 8};
  CHECK(hs::detail::breaks_rarely(down, down + 2, down + 10, goes_down, less));
  CHECK(goes_down);
  const int neither[] = {1, 9, 2, 7, 3, 8, 4, 6, 2, 5};
  goes_down = false;
  CHECK(!hs::detail::breaks_rarely(neither, neither + 2, neither + 10,
                                   goes_down, less));
}
CONSTEXPR_TEST(algorithm, sorts_with_all_kinds) {
  kinds::each<level::random_access>([](auto it) {
    check_size<int>(it, 40, 0, hs::less<int>());
    check_size<careful>(it, 30, 1, less_answer());
  });
}
CONSTEXPR_TEST(algorithm, sorts_without_a_comparison) {
  int row[] = {3, 1, 4, 1, 5, 9, 2, 6, 5};
  hs::sort(row, row + 9);
  CHECK(kinds::holds(row, {1, 1, 2, 3, 4, 5, 5, 6, 9}));
  hs::sort(row, row);
  double few[] = {2.5, -1, 0.5};
  hs::sort(few, few + 3);
  CHECK(kinds::holds(few, {-1.0, 0.5, 2.5}));
}
CONSTEXPR_TEST(algorithm, sorts_many_numbers_in_every_order) {
  constexpr int size = 90;
  for (int order = 0; order < orders; ++order) {
    double row[size] = {};
    double before[size] = {};
    kinds::dice dice;
    for (int i = 0; i < size; ++i) {
      row[i] = number(order, i, size, dice) / 2.0;
      before[i] = row[i];
    }
    hs::sort(row, row + size);
    CHECK(kinds::has_all_of(row, before, size));
    for (int i = 1; i < size; ++i) {
      CHECK(row[i - 1] <= row[i]);
    }
  }
}

namespace {
/// Sorts numbers with a NaN at two places, and looks for both afterwards.
void sort_around_nan(int size, int place) {
  double row[12] = {};
  for (int i = 0; i < size; ++i) {
    row[i] = i == place || i == size / 2 ? __builtin_nan("") : i * 5 % 7;
  }
  hs::sort(row, row + size);
  int found = 0;
  for (int i = 0; i < size; ++i) {
    found += row[i] == row[i] ? 0 : 1;
  }
  CHECK_EQ(found, place == size / 2 ? 1 : 2);
}
} // namespace

TEST(algorithm, stays_inside_when_no_order_is_right) {
  // Nothing is less than NaN, and NaN is less than nothing. In a constant clang
  // doesn't compare it at all.
  for (int size = 1; size <= 12; ++size) {
    for (int place = 0; place < size; ++place) {
      sort_around_nan(size, place);
    }
  }
}
TEST(algorithm, sorts_every_size) { // Too many steps for a constant.
  for (int size = 0; size <= 62; ++size) {
    for (int order = 0; order < orders; ++order) {
      check_size<int>(kinds::pointer_maker(), size, order, hs::less<>());
      check_size<short>(kinds::pointer_maker(), size, order, hs::greater<>());
      check_size<careful>(kinds::pointer_maker(), size, order, less_answer());
      check_size<double>(kinds::maker<hs::random_access_iterator_tag>(), size,
                         order, hs::less<>());
    }
  }
}

namespace {
/// Lets std sort. Inside of another function GCC 13 and 14 take the memory of a
/// vector for something else, and warn of it.
template <class Row, class Compare>
HEADSTART_NEVER_INLINE void let_std_sort(Row &row, Compare less) {
  std::sort(row.begin(), row.end(), less);
}
/// Sorts elements as std does. `make` turns a number into an element.
template <class Make, class Compare>
void sort_beside_std(Make make, Compare less, int size, int order) {
  kinds::dice dice;
  std::vector<decltype(make(0))> mine;
  for (int i = 0; i < size; ++i) {
    mine.push_back(make(number(order, i, size, dice)));
  }
  auto other = mine;
  hs::sort(mine.begin(), mine.end(), less);
  let_std_sort(other, less);
  CHECK(mine == other);
}
template <class Make, class Compare>
void compare_with_std(Make make, Compare less) {
  for (const int size : {100, 129, 1000, 5000}) {
    for (int order = 0; order < orders; ++order) {
      sort_beside_std(make, less, size, order);
    }
  }
}
struct record {
  int key;
  char rest[20];
  friend bool operator==(const record &a, const record &b) {
    return a.key == b.key && a.rest[19] == b.rest[19];
  }
};
/// Copied as bytes, but not made of nothing, and too large to be light.
struct heavy {
  explicit heavy(int number) : key(number) { rest[90] = number; }
  int key;
  int rest[100];
  friend bool operator==(const heavy &a, const heavy &b) {
    return a.key == b.key && a.rest[90] == b.rest[90];
  }
};
struct light {
  explicit light(int number) : key(number) {}
  int key;
  friend bool operator==(light a, light b) { return a.key == b.key; }
};
constexpr auto by_key = [](const auto &a, const auto &b) {
  return a.key < b.key;
};
} // namespace

TEST(algorithm, sorts_like_std) { // Not in a constant, where std can't.
  compare_with_std([](int x) { return x; }, hs::less<>());
  compare_with_std([](int x) { return x; }, std::greater<>());
  compare_with_std([](int x) { return static_cast<char>(x % 100); },
                   std::less<>());
  compare_with_std([](int x) { return x / 7.0; }, std::less<>());
  compare_with_std([](int x) { return std::to_string(x); }, std::less<>());
  compare_with_std([](int x) { return std::pair<int, int>(x % 10, x); },
                   std::less<>());
  compare_with_std(
      [](int x) {
        record made = {x, {}};
        made.rest[19] = static_cast<char>(x % 100);
        return made;
      },
      by_key);
  compare_with_std([](int x) { return heavy(x); }, by_key);
  compare_with_std([](int x) { return light(x); }, by_key);
}

TEST(algorithm, sorts_elements_that_only_move) { // unique_ptr of std.
  std::vector<std::unique_ptr<int>> row;
  for (int i = 0; i < 500; ++i) {
    row.push_back(std::make_unique<int>(i * 317 % 500));
  }
  hs::sort(row.begin(), row.end(),
           [](const auto &a, const auto &b) { return *a < *b; });
  for (int i = 0; i < 500; ++i) {
    CHECK_EQ(*row[static_cast<std::size_t>(i)], i);
  }
}

TEST(algorithm, sorts_bits) { // vector<bool> has no references to its elements.
  std::vector<bool> bits(100);
  for (std::size_t i = 0; i < 100; i += 3) {
    bits[i] = true;
  }
  hs::sort(bits.begin(), bits.end());
  for (std::size_t i = 0; i < 100; ++i) {
    CHECK_EQ(static_cast<bool>(bits[i]), i >= 66);
  }
}

namespace {
/// Answers so that the pivot is always among the smallest: a value is decided
/// only when it has to be, and then as the next one. After M. D. McIlroy, A
/// Killer Adversary for Quicksort.
struct adversary {
  std::vector<int> values;
  int decided = 0;
  int candidate = 0;
  long asked = 0;

  explicit adversary(int size) : values(static_cast<std::size_t>(size), size) {}
  int &value(int i) { return values[static_cast<std::size_t>(i)]; }
  bool less(int a, int b) {
    ++asked;
    const int open = static_cast<int>(values.size());
    if (value(a) == open && value(b) == open) {
      value(a == candidate ? a : b) = decided++;
    }
    if (value(a) == open) {
      candidate = a;
    } else if (value(b) == open) {
      candidate = b;
    }
    return value(a) < value(b);
  }
};
/// Sorts what the adversary answers for, as numbers of its values.
template <class T> long ask_adversary(int size) {
  adversary enemy(size);
  std::vector<T> row;
  for (int i = 0; i < size; ++i) {
    row.emplace_back(i);
  }
  hs::sort(row.begin(), row.end(), [&](const T &a, const T &b) {
    return enemy.less(static_cast<int>(a), static_cast<int>(b));
  });
  for (std::size_t i = 1; i < row.size(); ++i) {
    CHECK(enemy.value(static_cast<int>(row[i - 1])) <=
          enemy.value(static_cast<int>(row[i])));
  }
  return enemy.asked;
}
/// A number that can't be copied as bytes.
struct slow_number {
  int value;
  explicit slow_number(int number) : value(number) {}
  slow_number(const slow_number &other) : value(other.value) {}
  slow_number &operator=(const slow_number &) = default;
  explicit operator int() const { return value; }
};
} // namespace

// The worst case is about running time, so a constant would prove nothing.
TEST(algorithm, no_order_makes_sorting_slow) {
  // 2^14 elements, so 14 comparisons for each would be the best.
  constexpr int size = 1 << 14;
  CHECK(ask_adversary<int>(size) < 4L * 14 * size);
  CHECK(ask_adversary<slow_number>(size) < 4L * 14 * size);
}

namespace {
template <class T, class Compare> void check_borders(Compare less) {
  for (int size = 0; size <= 300; size += 1 + size / 8) {
    std::vector<T> row(static_cast<std::size_t>(size) + 2, T(1));
    row.front() = T(77);
    row.back() = T(88);
    kinds::dice dice;
    const int order = size % 2 == 0 ? 0 : 8;
    for (int i = 1; i <= size; ++i) {
      row[static_cast<std::size_t>(i)] = T(number(order, i, size, dice));
    }
    hs::sort(row.begin() + 1, row.end() - 1, less);
    CHECK(row.front() == T(77) && row.back() == T(88));
  }
}
} // namespace

// Whoever compares like this has made a mistake, but nothing around the range
// may change because of it.
TEST(algorithm, a_wrong_comparison_stays_inside) {
  kinds::dice dice;
  const auto random = [&](const auto &, const auto &) {
    return dice.below(2) == 0;
  };
  const auto always = [](const auto &, const auto &) { return true; };
  const auto often_right = [&](const auto &a, const auto &b) {
    return (a < b) != (dice.below(40) == 0);
  };
  check_borders<int>(random);
  check_borders<int>(always);
  check_borders<int>(often_right);
  check_borders<careful>(random);
  check_borders<careful>(always);
}

namespace {
/// It has a constructor for everything. That takes an element that isn't const,
/// too, and rather than the one for copies.
struct greedy {
  int value = 0;
  constexpr greedy() = default;
  constexpr greedy(const greedy &) = default;
  constexpr greedy(greedy &&) = default;
  constexpr greedy &operator=(const greedy &) = default;
  constexpr greedy &operator=(greedy &&) = default;
  // NOLINTNEXTLINE(bugprone-forwarding-reference-overload): it is for this.
  template <class T> constexpr greedy(T &&) : value(-1) {}
};
constexpr void mix(greedy (&a)[24]) {
  for (int i = 0; i < 24; ++i) {
    a[i].value = (i * 7) % 24;
  }
}
constexpr bool counts_up(const greedy (&a)[24]) {
  for (int i = 0; i < 24; ++i) {
    if (a[i].value != i) {
      return false;
    }
  }
  return true;
}
} // namespace

CONSTEXPR_TEST(algorithm, copies_nothing_with_a_constructor_for_everything) {
  const auto less = [](const greedy &x, const greedy &y) {
    return x.value < y.value;
  };
  const auto is_low = [](const greedy &x) { return x.value < 12; };
  greedy a[24];
  mix(a);
  hs::sort(a, a + 24, less);
  CHECK(counts_up(a));
  mix(a);
  hs::stable_sort(a, a + 24, less);
  CHECK(counts_up(a));
  mix(a);
  CHECK(hs::partition(a, a + 24, is_low) == a + 12);
  hs::nth_element(a, a + 12, a + 24, less);
  CHECK(a[12].value == 12);
  hs::sort(a, a + 12, less);
  hs::sort(a + 12, a + 24, less);
  hs::inplace_merge(a, a + 12, a + 24, less);
  CHECK(counts_up(a));
}

CONSTEXPR_TEST(algorithm, sorts_a_heap) {
  int row[] = {3, 1, 4, 1, 5, 9, 2, 6, 5};
  hs::make_heap(row, row + 9);
  hs::sort_heap(row, row + 9);
  CHECK(kinds::holds(row, {1, 1, 2, 3, 4, 5, 5, 6, 9}));
  hs::make_heap(row, row + 9, hs::greater<>());
  hs::sort_heap(row, row + 9, hs::greater<>());
  CHECK(kinds::holds(row, {9, 6, 5, 5, 4, 3, 2, 1, 1}));
}

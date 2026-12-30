// next_permutation, prev_permutation and is_permutation.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>

namespace hs = headstart;
using kinds::careful;
using kinds::level;

namespace {
struct less_answer {
  constexpr kinds::answer operator()(const careful &a, const careful &b) const {
    return {a.value < b.value};
  }
};
constexpr int as_number(const careful (&row)[4]) {
  return (row[0].value * 1000) + (row[1].value * 100) + (row[2].value * 10) +
         row[3].value;
}
/// Goes through all orders of four elements, up and down again.
template <class Make>
constexpr void go_through(Make it, const int (&smallest)[4], int orders) {
  careful row[4] = {};
  for (int i = 0; i < 4; ++i) {
    row[i] = careful(smallest[i]);
  }
  const int first = as_number(row);
  int seen = 1;
  for (int last = first;
       hs::next_permutation(it(row + 0), it(row + 4), less_answer()); ++seen) {
    CHECK(as_number(row) > last);
    last = as_number(row);
  }
  CHECK_EQ(seen, orders);
  CHECK_EQ(as_number(row), first);
  CHECK(!hs::prev_permutation(it(row + 0), it(row + 4), less_answer()));
  for (int last = as_number(row);
       hs::prev_permutation(it(row + 0), it(row + 4), less_answer()); --seen) {
    CHECK(as_number(row) < last);
    last = as_number(row);
  }
  CHECK_EQ(seen, 1);
  CHECK(!hs::next_permutation(it(row + 0), it(row + 4), less_answer()));
  CHECK_EQ(as_number(row), first);
}
} // namespace

CONSTEXPR_TEST(algorithm, goes_through_all_orders) {
  kinds::each<level::bidirectional>([](auto it) {
    go_through(it, {1, 2, 3, 4}, 24);
    go_through(it, {1, 1, 2, 2}, 6);
    go_through(it, {1, 2, 2, 2}, 4);
    go_through(it, {3, 3, 3, 3}, 1);
    int one = 5;
    CHECK(!hs::next_permutation(it(&one), it(&one)));
    CHECK(!hs::next_permutation(it(&one), it(&one + 1)));
    CHECK(!hs::prev_permutation(it(&one), it(&one)));
    CHECK(!hs::prev_permutation(it(&one), it(&one + 1)));
    int row[] = {1, 3, 2};
    CHECK(hs::next_permutation(it(row + 0), it(row + 3)));
    CHECK(kinds::holds(row, {2, 1, 3}));
    CHECK(hs::prev_permutation(it(row + 0), it(row + 3)));
    CHECK(kinds::holds(row, {1, 3, 2}));
  });
}

namespace {
/// Digit `at` of a number with base 3.
constexpr int digit(int number, int at) {
  for (; at > 0; --at) {
    number /= 3;
  }
  return number % 3;
}
/// Compares two rows of four with the numbers of their digits.
template <class Make> constexpr void check_rows(Make it, int a, int b) {
  int row[4] = {};
  long other[5] = {0, 0, 0, 0, 1};
  int counts[3] = {};
  for (int i = 0; i < 4; ++i) {
    row[i] = digit(a, i);
    other[i] = digit(b, i);
    ++counts[row[i]];
    --counts[other[i]];
  }
  const bool are_alike = counts[0] == 0 && counts[1] == 0 && counts[2] == 0;
  const auto same = [](long x, long y) { return kinds::answer{x == y}; };
  const auto from = it(row + 0);
  const auto to = it(row + 4);
  CHECK_EQ(hs::is_permutation(from, to, it(other + 0)), are_alike);
  CHECK_EQ(hs::is_permutation(from, to, it(other + 0), same), are_alike);
  CHECK_EQ(hs::is_permutation(from, to, it(other + 0), it(other + 4)),
           are_alike);
  CHECK_EQ(hs::is_permutation(from, to, it(other + 0), it(other + 4), same),
           are_alike);
  CHECK(!hs::is_permutation(from, to, it(other + 0), it(other + 5)));
  CHECK(!hs::is_permutation(from, to, it(other + 0), it(other + 3), same));
}
} // namespace

CONSTEXPR_TEST(algorithm, knows_the_same_elements_in_another_order) {
  kinds::each<level::forward>([](auto it) {
    for (int a = 0; a < 81; a += 10) {
      check_rows(it, a, a);
      check_rows(it, a, 80 - a);
      check_rows(it, a, a * 7 % 81);
      check_rows(it, a, a * 27 % 80);
    }
    const int row[] = {1, 2, 3, 1};
    const int same_order[] = {3, 1, 1, 2};
    CHECK(hs::is_permutation(it(row + 0), it(row + 4), it(same_order + 0)));
    CHECK(hs::is_permutation(it(row + 0), it(row + 0), it(row + 1)));
    CHECK(
        hs::is_permutation(it(row + 0), it(row + 0), it(row + 1), it(row + 1)));
  });
}
TEST(algorithm, knows_all_small_orders) { // Too many steps for a constant.
  for (int a = 0; a < 81; ++a) {
    for (int b = 0; b < 81; ++b) {
      check_rows(kinds::pointer_maker(), a, b);
    }
  }
}

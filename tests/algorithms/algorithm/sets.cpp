// includes, set_union, set_intersection, set_difference and
// set_symmetric_difference.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/functional.hpp>

namespace hs = headstart;
using kinds::level;
using kinds::place;

namespace {
/// An element that says which range it comes from. That doesn't count when two
/// of them are compared.
struct member {
  int key;
  int range;
  friend constexpr bool operator==(const member &a, const member &b) {
    return a.key == b.key && a.range == b.range;
  }
};
struct by_key {
  constexpr kinds::answer operator()(const member &a, const member &b) const {
    return {a.key < b.key};
  }
};
/// Two rows with 0 to 3 elements of each key. The digits of a number say how
/// many.
struct both_rows {
  member a[9] = {};
  member b[9] = {};
  int a_size = 0;
  int b_size = 0;
  constexpr explicit both_rows(int number) {
    for (int key = 0; key < 3; ++key) {
      for (int i = number % 4; i > 0; --i) {
        a[a_size++] = {key, 1};
      }
      number /= 4;
      for (int i = number % 4; i > 0; --i) {
        b[b_size++] = {key, 2};
      }
      number /= 4;
    }
  }
};
constexpr int count_key(const member *row, int size, int key) {
  int found = 0;
  for (int i = 0; i < size; ++i) {
    found += row[i].key == key ? 1 : 0;
  }
  return found;
}
/// What should come out: from the first row `from_a(m, n)` of each key, and
/// then from the second one `from_b(m, n)`, if they have m and n of it.
struct expected_row {
  member row[18] = {};
  int size = 0;
  template <class A, class B>
  constexpr expected_row(const both_rows &rows, A from_a, B from_b) {
    for (int key = 0; key < 3; ++key) {
      const int m = count_key(rows.a, rows.a_size, key);
      const int n = count_key(rows.b, rows.b_size, key);
      add(key, 1, from_a(m, n));
      add(key, 2, from_b(m, n));
    }
  }
  constexpr void add(int key, int range, int count) {
    for (; count > 0; --count) {
      row[size++] = {key, range};
    }
  }
  constexpr bool is(const member *made, const member *end) const {
    for (int i = 0; i < size; ++i) {
      if (!(made[i] == row[i])) {
        return false;
      }
    }
    return end == made + size;
  }
};
constexpr int none(int, int) { return 0; }
constexpr int first_ones(int m, int) { return m; }
constexpr int smaller(int m, int n) { return m < n ? m : n; }
constexpr int more_in_a(int m, int n) { return m > n ? m - n : 0; }
constexpr int more_in_b(int m, int n) { return m < n ? n - m : 0; }

template <class Make> constexpr void check_sets(Make it, int number) {
  const both_rows rows(number);
  const auto a = it(rows.a + 0);
  const auto a_end = it(rows.a + rows.a_size);
  const auto b = it(rows.b + 0);
  const auto b_end = it(rows.b + rows.b_size);
  const by_key less;
  member made[18] = {};
  const auto end = [&](auto result) { return place(result); };
  const auto to = it(made + 0);
  CHECK(expected_row(rows, first_ones, more_in_b)
            .is(made, end(hs::set_union(a, a_end, b, b_end, to, less))));
  CHECK(expected_row(rows, smaller, none)
            .is(made, end(hs::set_intersection(a, a_end, b, b_end, to, less))));
  CHECK(expected_row(rows, more_in_a, none)
            .is(made, end(hs::set_difference(a, a_end, b, b_end, to, less))));
  CHECK(expected_row(rows, more_in_a, more_in_b)
            .is(made, end(hs::set_symmetric_difference(a, a_end, b, b_end, to,
                                                       less))));
  CHECK_EQ(hs::includes(a, a_end, b, b_end, less),
           expected_row(rows, none, more_in_b).size == 0);
}
} // namespace

CONSTEXPR_TEST(algorithm, joins_sets_with_all_kinds) {
  kinds::each<level::input>([](auto it) {
    for (int number = 0; number < 4096; number += 241) {
      check_sets(it, number);
    }
  });
}
TEST(algorithm, joins_all_small_sets) { // Too many steps for a constant.
  for (int number = 0; number < 4096; ++number) {
    check_sets(kinds::pointer_maker(), number);
  }
}
CONSTEXPR_TEST(algorithm, joins_sets_without_a_comparison) {
  const int a[] = {1, 3, 5};
  const long b[] = {2, 3};
  long made[5] = {};
  CHECK(hs::set_union(a, a + 3, b, b + 2, made) == made + 4);
  CHECK(kinds::holds(made, {1, 2, 3, 5, 0}));
  CHECK(hs::set_intersection(a, a + 3, b, b + 2, made) == made + 1);
  CHECK_EQ(made[0], 3);
  CHECK(hs::set_difference(a, a + 3, b, b + 2, made) == made + 2);
  CHECK(kinds::holds(made, {1, 5, 3, 5, 0}));
  CHECK(hs::set_symmetric_difference(a, a + 3, b, b + 2, made) == made + 3);
  CHECK(kinds::holds(made, {1, 2, 5, 5, 0}));
  CHECK(!hs::includes(a, a + 3, b, b + 2) &&
        hs::includes(a, a + 3, b + 1, b + 2));
  const int down[] = {5, 3, 1};
  CHECK(hs::includes(down, down + 3, down + 1, down + 3, hs::greater<>()));
}

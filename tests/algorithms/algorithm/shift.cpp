// iter_swap, swap_ranges, shift_left and shift_right.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>

namespace hs = headstart;
using kinds::careful;
using kinds::level;
using kinds::place;

CONSTEXPR_TEST(algorithm, swaps_elements) {
  kinds::each<level::forward>([](auto it) {
    careful row[] = {{1}, {2}, {3}, {4}, {5}};
    hs::iter_swap(it(row + 0), row + 4);
    CHECK_EQ(row[0].value, 5);
    CHECK_EQ(row[4].value, 1);
    careful other[] = {{7}, {8}, {9}};
    CHECK(place(hs::swap_ranges(it(row + 1), it(row + 3), it(other + 1))) ==
          other + 3);
    CHECK(kinds::holds(
        row, {careful(5), careful(8), careful(9), careful(4), careful(1)}));
    CHECK(kinds::holds(other, {careful(7), careful(2), careful(3)}));
    CHECK(place(hs::swap_ranges(it(row + 1), it(row + 1), it(other + 1))) ==
          other + 1);
  });
}

// Nobody can copy an array, but the rows of a table can change places. In a
// constant Visual Studio takes the name of the first row for the whole table,
// and (&row)[0] is that row for every compiler, see docs/not-constexpr.md.
CONSTEXPR_TEST(algorithm, swaps_the_rows_of_a_table) {
  int table[4][2] = {{1, 10}, {2, 20}, {3, 30}, {4, 40}};
  hs::reverse(table, table + 4);
  CHECK(table[0][0] == 4 && table[0][1] == 40 && table[3][1] == 10);
  hs::iter_swap(table, table + 1);
  CHECK(hs::swap_ranges(table, table + 2, table + 2) == table + 4);
  CHECK(table[0][0] == 2 && table[1][1] == 10 && table[2][1] == 30);
  const auto is_less = [](const int (&a)[2], const int (&b)[2]) {
    return (&a)[0][0] < (&b)[0][0];
  };
  CHECK(hs::next_permutation(table, table + 4, is_less));
  CHECK(table[1][0] == 1 && table[2][0] == 4 && table[3][1] == 30);
  const auto is_odd = [](const int (&row)[2]) { return (&row)[0][0] % 2 == 1; };
  CHECK(hs::partition(table, table + 4, is_odd) == table + 2);
  CHECK(is_odd(table[0]) && is_odd(table[1]) && !is_odd(table[2]));
}

namespace {
/// Moves six elements, or none of them.
template <class Make> constexpr void shift_both(Make it, int places) {
  careful row[8] = {{-1}, {0}, {1}, {2}, {3}, {4}, {5}, {-1}};
  careful *const first = row + 1;
  careful *const last = row + 7;
  const int left = places < 6 ? 6 - places : 0;
  CHECK(place(hs::shift_left(it(first), it(last), places)) == first + left);
  for (int i = 0; i < left; ++i) {
    CHECK(first[i] == careful(i + places));
  }
  for (int i = 0; i < 6; ++i) {
    first[i] = careful(i);
  }
  CHECK(place(hs::shift_right(it(first), it(last), places)) ==
        (places < 6 ? first + places : last));
  for (int i = 0; i < left; ++i) {
    CHECK(first[i + places] == careful(i));
  }
  CHECK(row[0] == careful(-1) && row[7] == careful(-1));
}
} // namespace

namespace {
/// Counts how often one of them changes places with another.
struct swapped {
  int value;
  int *swaps;
  friend constexpr void swap(swapped &a, swapped &b) noexcept {
    const swapped old = a;
    a = b;
    b = old;
    ++*a.swaps;
  }
};
} // namespace

CONSTEXPR_TEST(algorithm, shifts_with_few_swaps) {
  for (int places = 1; places < 6; ++places) {
    int swaps = 0;
    swapped row[] = {{0, &swaps}, {1, &swaps}, {2, &swaps},
                     {3, &swaps}, {4, &swaps}, {5, &swaps}};
    const auto it = kinds::maker<hs::forward_iterator_tag>();
    CHECK(place(hs::shift_right(it(row + 0), it(row + 6), places)) ==
          row + places);
    CHECK_EQ(row[5].value, 5 - places);
    CHECK_EQ(swaps, 6 - places); // one for each element that is still there
  }
}
CONSTEXPR_TEST(algorithm, shifts_with_all_kinds) {
  kinds::each<level::forward>([](auto it) {
    for (int places = 0; places <= 8; ++places) {
      shift_both(it, places);
    }
    // If nothing would be left, nothing changes.
    int row[] = {1, 2, 3};
    CHECK(place(hs::shift_left(it(row + 0), it(row + 3), 3)) == row);
    CHECK(place(hs::shift_right(it(row + 0), it(row + 3), 4)) == row + 3);
    CHECK(kinds::holds(row, {1, 2, 3}));
    CHECK(place(hs::shift_left(it(row + 0), it(row + 0), 1)) == row);
    CHECK(place(hs::shift_right(it(row + 0), it(row + 0), 1)) == row);
  });
}

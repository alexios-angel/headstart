// min_element, max_element and minmax_element.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/functional.hpp>

namespace hs = headstart;
using kinds::level;
using kinds::place;

namespace {
/// Looks for the smallest and the largest ones, and counts the comparisons.
template <class Make>
constexpr void check_row(Make it, const int *row, int size) {
  int smallest = 0;
  int largest = 0;
  int last_largest = 0;
  for (int i = 1; i < size; ++i) {
    smallest = row[i] < row[smallest] ? i : smallest;
    largest = row[i] > row[largest] ? i : largest;
    last_largest = row[i] >= row[last_largest] ? i : last_largest;
  }
  int asked = 0;
  const auto less = [&asked](int a, int b) {
    ++asked;
    return kinds::answer{a < b};
  };
  const int others = size > 0 ? size - 1 : 0;
  const auto first = it(row + 0);
  const auto last = it(row + size);
  CHECK(place(hs::min_element(first, last, less)) == row + smallest);
  CHECK_EQ(asked, others);
  CHECK(place(hs::max_element(first, last, less)) == row + largest);
  CHECK_EQ(asked, 2 * others);
  const auto both = hs::minmax_element(first, last, less);
  CHECK(place(both.first) == row + smallest);
  CHECK(place(both.second) == row + last_largest);
  CHECK(asked <= (2 * others) + (3 * others / 2));
  CHECK(place(hs::min_element(first, last)) == row + smallest);
  CHECK(place(hs::max_element(first, last)) == row + largest);
  CHECK(place(hs::minmax_element(first, last).second) == row + last_largest);
}
} // namespace

CONSTEXPR_TEST(algorithm, finds_the_smallest_and_the_largest) {
  kinds::each<level::forward>([](auto it) {
    kinds::dice dice;
    for (int round = 0; round < 48; ++round) {
      const int row[] = {dice.below(4), dice.below(4), dice.below(4),
                         dice.below(4), dice.below(4), dice.below(4),
                         dice.below(4)};
      check_row(it, row, round % 8);
    }
  });
}
CONSTEXPR_TEST(algorithm, finds_them_in_another_order) {
  const double row[] = {2, 7, 1, 7, 1};
  CHECK(hs::min_element(row, row + 5, hs::greater<>()) == row + 1);
  CHECK(hs::max_element(row, row + 5, hs::greater<>()) == row + 2);
  CHECK(hs::minmax_element(row, row + 5, hs::greater<>()).first == row + 1);
  CHECK(hs::minmax_element(row, row + 5, hs::greater<>()).second == row + 4);
}

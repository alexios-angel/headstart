// needs: c++20
#include "algorithms/range_kinds.hpp"

#include <headstart/algorithm.hpp>

namespace hs = headstart;
namespace ranges = headstart::ranges;
using hs::detail::level;
using kinds::careful;
using kinds::each_range;
using kinds::gone;
using kinds::place;

namespace {
constexpr int minus(int a, int b) { return a - b; }
/// Halves, so that the type of the result isn't that of the elements.
constexpr double add_half(double sum, int x) { return sum + (x / 2.0); }
constexpr careful join(careful &&a, const careful &b) {
  return {(10 * careful(static_cast<careful &&>(a)).value) + b.value};
}
} // namespace

CONSTEXPR_TEST(ranges_fold, from_the_left) {
  int a[] = {3, 1, 4};
  each_range<level::input>(
      a, [](auto &&r) { CHECK_EQ(ranges::fold_left(r, 20, minus), 12); });
  each_range<level::input>(a, [&](auto &&r) {
    const auto [end, value] = ranges::fold_left_with_iter(r, 20, minus);
    CHECK(place(end) == a + 3 && value == 12);
  });
  // The first call makes a double of the int.
  CHECK_EQ(ranges::fold_left(a, 1, add_half), 5.0);
  CHECK_EQ(ranges::fold_left(a, a, 1, add_half), 1.0);
  static_assert(
      hs::is_same_v<decltype(ranges::fold_left(a, 1, add_half)), double>);
  static_assert(hs::is_same_v<
                decltype(ranges::fold_left_with_iter(gone{}, 1, add_half)),
                ranges::fold_left_with_iter_result<ranges::dangling, double>>);
}
CONSTEXPR_TEST(ranges_fold, from_the_right) {
  int a[] = {3, 1, 4};
  each_range<level::bidirectional>(a, [](auto &&r) {
    CHECK_EQ(ranges::fold_right(r, 20, minus), 3 - (1 - (4 - 20)));
  });
  CHECK_EQ(ranges::fold_right(a, a, 20, minus), 20);
  const auto half_of = [](int x, double sum) { return sum + (x / 2.0); };
  CHECK_EQ(ranges::fold_right(a, 1, half_of), 5.0);
}
CONSTEXPR_TEST(ranges_fold, values_can_be_iterators) {
  int a[] = {3, 1, 4};
  int other[9] = {};
  const auto go_on = [](int *at, int steps) { return at + steps; };
  // The range is gone after the call, but not the one that the value leads to.
  CHECK(ranges::fold_left(gone{a, {a + 3}}, other, go_on) == other + 8);
  CHECK(ranges::fold_left_with_iter(gone{a, {a + 3}}, other, go_on).value ==
        other + 8);
}
CONSTEXPR_TEST(ranges_fold, values_are_moved) {
  careful a[] = {3, 1, 4};
  CHECK_EQ(ranges::fold_left(a, careful(2), join), careful(2314));
  const auto turned = [](const careful &b, careful &&value) {
    return join(static_cast<careful &&>(value), b);
  };
  CHECK_EQ(ranges::fold_right(a, careful(2), turned), careful(2413));
}

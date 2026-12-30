// needs: c++23
#include "algorithms/range_kinds.hpp"

#include <headstart/algorithm.hpp>

namespace hs = headstart;
namespace ranges = headstart::ranges;
using hs::detail::level;
using kinds::careful;
using kinds::each_range;
using kinds::gone;
using kinds::part;
using kinds::place;
using kinds::stop;

namespace {
constexpr int minus(int a, int b) { return a - b; }
/// Adds, and half more to an int, which shows what type it was called with.
constexpr auto add_to = [](auto sum, int x) {
  return sum + x + (hs::is_same_v<decltype(sum), int> ? 0.5 : 0.0);
};
/// Can stand for the next one, so the value of a fold can be an iterator.
struct node {
  node *next;
  constexpr operator node *() const { return next; }
};
constexpr careful join(careful &&a, const careful &b) {
  return {(10 * careful(static_cast<careful &&>(a)).value) + b.value};
}
} // namespace

CONSTEXPR_TEST(ranges_fold_first, from_the_first_element) {
  int a[] = {3, 1, 4};
  each_range<level::input>(a, [](auto &&r) {
    const auto value = ranges::fold_left_first(r, minus);
    CHECK(value.has_value() && *value == -2);
  });
  each_range<level::input>(a, [&](auto &&r) {
    const auto [end, value] = ranges::fold_left_first_with_iter(r, minus);
    CHECK(place(end) == a + 3 && value.has_value() && *value == -2);
  });
  CHECK(!ranges::fold_left_first(a, a, minus).has_value());
  CHECK(ranges::fold_left_first_with_iter(a, a, minus).in == a);
  CHECK_EQ(*ranges::fold_left_first(a, a + 1, minus), 3);
  static_assert(
      hs::is_same_v<decltype(ranges::fold_left_first_with_iter(gone{}, minus)),
                    ranges::fold_left_first_with_iter_result<
                        ranges::dangling, hs::optional<int>>>);
}
CONSTEXPR_TEST(ranges_fold_first, the_first_element_becomes_a_result) {
  int a[] = {3, 1, 4};
  CHECK_EQ(*ranges::fold_left_first(a, add_to), 8.0);
  // From the right it stays as it is.
  const auto add_from = [](int x, auto sum) { return add_to(sum, x); };
  CHECK_EQ(*ranges::fold_right_last(a, add_from), 8.5);
}
CONSTEXPR_TEST(ranges_fold_first, from_the_last_element) {
  int a[] = {3, 1, 4};
  each_range<level::bidirectional>(a, [](auto &&r) {
    const auto value = ranges::fold_right_last(r, minus);
    CHECK(value.has_value() && *value == 3 - (1 - 4));
  });
  CHECK(!ranges::fold_right_last(a, a, minus).has_value());
  CHECK_EQ(*ranges::fold_right_last(a, a + 1, minus), 3);
}
CONSTEXPR_TEST(ranges_fold_first, values_can_be_iterators) {
  node chain[3] = {{&chain[1]}, {&chain[2]}, {nullptr}};
  const auto follow = [](node *, const node &x) { return x.next; };
  CHECK(*ranges::fold_left_first(part<node *, stop<node>>{chain, {chain + 2}},
                                 follow) == chain + 2);
}
CONSTEXPR_TEST(ranges_fold_first, values_are_moved) {
  careful a[] = {3, 1, 4};
  CHECK_EQ(*ranges::fold_left_first(a, join), careful(314));
  const auto turned = [](const careful &b, careful &&value) {
    return join(static_cast<careful &&>(value), b);
  };
  CHECK_EQ(*ranges::fold_right_last(a, turned), careful(413));
}

// needs: c++20
#include "algorithms/range_kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/functional.hpp>

namespace hs = headstart;
namespace ranges = headstart::ranges;
using hs::detail::level;
using kinds::careful;
using kinds::each_range;
using kinds::gone;
using kinds::item;
using kinds::place;

namespace {
constexpr int whole(int x) { return x / 10; }
constexpr bool has_less_tens(int a, int b) { return a / 10 < b / 10; }

/// A number that isn't there any more once it was moved away.
struct lent {
  int value;
  constexpr lent(int number) : value(number) {}
  constexpr lent(const lent &other) = default;
  constexpr lent(lent &&other) noexcept : value(other.value) {
    other.value = 0;
  }
};
constexpr bool takes_both(lent a, lent b) { return a.value < b.value; }
constexpr bool takes_only_its_own(lent &&a, lent &&b) {
  return a.value < b.value;
}
} // namespace

CONSTEXPR_TEST(ranges_min_max, places) {
  // By tens, two are the smallest and two are the largest.
  int a[] = {21, 12, 33, 11, 34, 22};
  each_range<level::forward>(a, [&](auto &&r) {
    CHECK(place(ranges::min_element(r)) == a + 3);
    CHECK(place(ranges::max_element(r)) == a + 4);
  });
  each_range<level::forward>(a, [&](auto &&r) {
    CHECK(place(ranges::min_element(r, has_less_tens)) == a + 1);
    CHECK(place(ranges::max_element(r, {}, whole)) == a + 2);
  });
  each_range<level::forward>(a, [&](auto &&r) {
    const auto [low, high] = ranges::minmax_element(r, {}, whole);
    CHECK(place(low) == a + 1 && place(high) == a + 4);
  });
  CHECK(ranges::min_element(a, a) == a && ranges::max_element(a, a) == a);
  CHECK(ranges::minmax_element(a, a).max == a);
  static_assert(
      hs::is_same_v<decltype(ranges::min_element(gone{})), ranges::dangling>);
  static_assert(hs::is_same_v<decltype(ranges::minmax_element(gone{})),
                              ranges::minmax_element_result<ranges::dangling>>);
}
CONSTEXPR_TEST(ranges_min_max, two_values) {
  const int a = 21;
  const int b = 22;
  CHECK(&(ranges::min)(a, b) == &a && &(ranges::max)(a, b) == &b);
  // Equal ones: the first one is both.
  CHECK(&(ranges::min)(a, b, {}, whole) == &a);
  CHECK(&(ranges::max)(a, b, {}, whole) == &a);
  CHECK(&(ranges::min)(a, b, ranges::greater()) == &b);
  const auto [low, high] = ranges::minmax(b, a);
  CHECK(&low == &a && &high == &b);
  const ranges::minmax_result<const int &> same =
      ranges::minmax(b, a, {}, whole);
  CHECK(&same.min == &b && &same.max == &a);
}
CONSTEXPR_TEST(ranges_min_max, values_of_a_range) {
  int a[] = {21, 12, 33, 11, 34, 22};
  each_range<level::input>(a, [](auto &&r) { CHECK_EQ((ranges::min)(r), 11); });
  each_range<level::input>(
      a, [](auto &&r) { CHECK_EQ((ranges::min)(r, {}, whole), 12); });
  each_range<level::input>(a, [](auto &&r) { CHECK_EQ((ranges::max)(r), 34); });
  each_range<level::input>(
      a, [](auto &&r) { CHECK_EQ((ranges::max)(r, has_less_tens), 33); });
  each_range<level::input>(a, [](auto &&r) {
    const auto [low, high] = ranges::minmax(r);
    CHECK(low == 11 && high == 34);
  });
  each_range<level::input>(a, [](auto &&r) {
    const auto [low, high] = ranges::minmax(r, {}, whole);
    CHECK(low == 12 && high == 34);
  });
}
CONSTEXPR_TEST(ranges_min_max, values_that_are_no_numbers) {
  careful a[] = {21, 12, 33, 11, 34, 22, 23};
  each_range<level::input>(a, [](auto &&r) {
    CHECK_EQ((ranges::min)(r, {}, &careful::value).value, 11);
  });
  each_range<level::input>(a, [](auto &&r) {
    CHECK_EQ((ranges::max)(r, {}, &careful::value).value, 34);
  });
  each_range<level::input>(a, [](auto &&r) {
    const auto [low, high] = ranges::minmax(r, {}, &careful::value);
    CHECK(low == careful(11) && high == careful(34));
  });
  item items[] = {{3, 'c'}};
  CHECK_EQ(ranges::minmax(items, {}, &item::key).max.name, 'c');
}
CONSTEXPR_TEST(ranges_min_max, values_that_are_moved_away) {
  using moving = hs::move_iterator<careful *>;
  // The smallest and the largest one is the same element here.
  careful one[] = {careful(7)};
  const auto [low, high] =
      ranges::minmax(kinds::part<moving, moving>{moving(one), moving(one + 1)},
                     {}, &careful::value);
  CHECK(low == careful(7) && high == careful(7));
  careful two[] = {careful(8), careful(7)};
  const auto both =
      ranges::minmax(kinds::part<moving, moving>{moving(two), moving(two + 2)},
                     {}, &careful::value);
  CHECK(both.min == careful(7) && both.max == careful(8));
}
CONSTEXPR_TEST(ranges_min_max, lists) {
  CHECK_EQ((ranges::min)({21, 12, 11}, {}, whole), 12);
  CHECK_EQ((ranges::max)({21, 12, 33}), 33);
  ranges::minmax_result<int> both = ranges::minmax({21, 12, 33});
  CHECK(both.min == 12 && both.max == 33);
  CHECK_EQ((ranges::max)({careful(1), careful(2)}, {}, &careful::value).value,
           2);
  static_assert(hs::is_same_v<decltype((ranges::min)({1, 2})), int>);
}
CONSTEXPR_TEST(ranges_min_max, between_two_values) {
  const int low = 20;
  const int high = 30;
  const int values[] = {19, 20, 25, 30, 31};
  CHECK(&ranges::clamp(values[0], low, high) == &low);
  CHECK(&ranges::clamp(values[1], low, high) == &values[1]);
  CHECK(&ranges::clamp(values[2], low, high) == &values[2]);
  CHECK(&ranges::clamp(values[3], low, high) == &values[3]);
  CHECK(&ranges::clamp(values[4], low, high) == &high);
  CHECK(&ranges::clamp(values[4], low, high, {}, whole) == &values[4]);
  CHECK(&ranges::clamp(values[0], high, low, ranges::greater()) == &low);
  int calls = 0;
  const auto by = [&calls](int x) {
    ++calls;
    return x;
  };
  CHECK(&ranges::clamp(values[4], low, high, {}, by) == &high);
  CHECK_EQ(calls, 3);
  const auto lend = [](int x) { return lent(x); };
  CHECK(&ranges::clamp(values[4], low, high, takes_both, lend) == &high);
  CHECK(&ranges::clamp(values[4], low, high, takes_only_its_own, lend) ==
        &high);
}

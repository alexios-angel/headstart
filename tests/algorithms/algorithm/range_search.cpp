// needs: c++20
#include "algorithms/range_kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/functional.hpp>

namespace hs = headstart;
namespace ranges = headstart::ranges;
using hs::detail::level;
using kinds::each_range;
using kinds::each_two;
using kinds::gone;
using kinds::item;
using kinds::place;

namespace {
constexpr bool is_even(int x) { return x % 2 == 0; }
constexpr bool is_same_way(int a, int b) { return a % 2 == b % 2; }
} // namespace

CONSTEXPR_TEST(ranges_search, first_element_with_a_value) {
  int a[] = {3, 1, 4, 1, 5};
  each_range<level::input>(
      a, [&](auto &&r) { CHECK(place(ranges::find(r, 1)) == a + 1); });
  each_range<level::input>(a, [&](auto &&r) {
    CHECK(place(ranges::find(r, -4, hs::negate<>())) == a + 2);
  });
  each_range<level::input>(
      a, [&](auto &&r) { CHECK(place(ranges::find(r, 7L)) == a + 5); });
  item items[] = {{3, 'c'}, {1, 'a'}, {4, 'd'}};
  CHECK(ranges::find(items, 'a', &item::name) == items + 1);
  CHECK(ranges::find(items, -4, &item::negative) == items + 2);
  CHECK(ranges::find(items, items + 1, 'a', &item::name) == items + 1);
  static_assert(hs::is_same_v<decltype(ranges::find(gone{a, {a + 5}}, 1)),
                              ranges::dangling>);
}
CONSTEXPR_TEST(ranges_search, first_element_that_passes) {
  int a[] = {3, 1, 4, 1, 5};
  each_range<level::input>(
      a, [&](auto &&r) { CHECK(place(ranges::find_if(r, is_even)) == a + 2); });
  each_range<level::input>(
      a, [&](auto &&r) { CHECK(place(ranges::find_if_not(r, is_even)) == a); });
  each_range<level::input>(a, [&](auto &&r) {
    CHECK(place(ranges::find_if(r, [](int x) { return x > 5; })) == a + 5);
  });
  // The test gets what the projection gives, and that is gone soon.
  item items[] = {{0, 'c'}, {1, 'a'}, {4, 'd'}};
  const auto is_one = [](const item &x) { return x.key == 1; };
  CHECK(ranges::find_if(items, hs::identity(), is_one) == items + 1);
  CHECK(ranges::find_if(items, &item::key) == items + 1);
  static_assert(hs::is_same_v<decltype(ranges::find_if(gone{}, is_even)),
                              ranges::dangling>);
}
CONSTEXPR_TEST(ranges_search, all_some_or_none) {
  int a[] = {2, 4, 5};
  each_range<level::input>(
      a, [](auto &&r) { CHECK(!ranges::all_of(r, is_even)); });
  each_range<level::input>(a,
                           [](auto &&r) { CHECK(ranges::any_of(r, is_even)); });
  each_range<level::input>(
      a, [](auto &&r) { CHECK(!ranges::none_of(r, is_even)); });
  each_range<level::input>(a, [](auto &&r) { CHECK(ranges::contains(r, 5)); });
  each_range<level::input>(a, [](auto &&r) { CHECK(!ranges::contains(r, 3)); });
  const auto is_large = [](int x) { return x > 5; };
  CHECK(ranges::all_of(a, a + 2, is_even));
  CHECK(!ranges::any_of(a, is_large) && ranges::none_of(a, is_large));
  CHECK(ranges::all_of(a, a, is_large) && ranges::none_of(a, a, is_even));
  CHECK(!ranges::any_of(a, a, is_even) && !ranges::contains(a, a, 2));
  item items[] = {{3, 'c'}, {1, 'a'}};
  CHECK(ranges::contains(items, 'a', &item::name));
}
CONSTEXPR_TEST(ranges_search, how_many) {
  int a[] = {3, 1, 4, 1, 5};
  each_range<level::input>(a,
                           [](auto &&r) { CHECK_EQ(ranges::count(r, 1), 2); });
  each_range<level::input>(
      a, [](auto &&r) { CHECK_EQ(ranges::count_if(r, is_even), 1); });
  CHECK_EQ(ranges::count(a, a, 3), 0);
  CHECK_EQ(ranges::count(a, true, is_even), 1);
  CHECK_EQ(ranges::count_if(a, is_even, [](int x) { return x + 1; }), 4);
}
CONSTEXPR_TEST(ranges_search, parts_of_a_split_range) {
  int split[] = {2, 4, 1, 3, 5};
  each_range<level::input>(
      split, [](auto &&r) { CHECK(ranges::is_partitioned(r, is_even)); });
  each_range<level::forward>(split, [&](auto &&r) {
    CHECK(place(ranges::partition_point(r, is_even)) == split + 2);
  });
  int mixed[] = {2, 1, 4};
  each_range<level::input>(
      mixed, [](auto &&r) { CHECK(!ranges::is_partitioned(r, is_even)); });
  CHECK(ranges::is_partitioned(mixed, mixed, is_even));
  CHECK(ranges::is_partitioned(split, split + 2, is_even));
  const auto more = [](int x) { return x + 1; };
  CHECK(!ranges::is_partitioned(split, is_even, more));
  CHECK(ranges::partition_point(split + 2, split + 5, is_even, more) ==
        split + 5);
}
CONSTEXPR_TEST(ranges_search, neighbors) {
  int a[] = {1, 2, 4, 4, 5};
  each_range<level::forward>(
      a, [&](auto &&r) { CHECK(place(ranges::adjacent_find(r)) == a + 2); });
  each_range<level::forward>(a, [&](auto &&r) {
    CHECK(place(ranges::adjacent_find(r, is_same_way)) == a + 1);
  });
  CHECK(ranges::adjacent_find(a, a + 3) == a + 3);
  CHECK(ranges::adjacent_find(a, a) == a);
  CHECK(ranges::adjacent_find(a, {}, [](int x) { return x / 2; }) == a + 2);
  static_assert(
      hs::is_same_v<decltype(ranges::adjacent_find(gone{})), ranges::dangling>);
}
CONSTEXPR_TEST(ranges_search, one_of_several) {
  int a[] = {3, 1, 4, 1, 5};
  int wanted[] = {5, 4};
  each_two<level::input, level::forward>(a, wanted, [&](auto &&r, auto &&some) {
    CHECK(place(ranges::find_first_of(r, some)) == a + 2);
  });
  CHECK(ranges::find_first_of(a, a + 2, wanted, wanted + 2) == a + 2);
  CHECK(ranges::find_first_of(a, a + 5, wanted, wanted) == a + 5);
  // Each range has its own projection.
  item items[] = {{3, 'c'}, {1, 'a'}, {4, 'd'}};
  char names[] = {'d', 'a'};
  CHECK(ranges::find_first_of(items, names, {}, &item::name) == items + 1);
  int less[] = {-4};
  CHECK(ranges::find_first_of(a, less, {}, {}, hs::negate<>()) == a + 2);
  static_assert(hs::is_same_v<decltype(ranges::find_first_of(gone{}, wanted)),
                              ranges::dangling>);
}
CONSTEXPR_TEST(ranges_search, a_part) {
  int a[] = {3, 1, 4, 1, 5};
  int part[] = {4, 1};
  each_two<level::forward, level::forward>(a, part, [](auto &&r, auto &&word) {
    CHECK(ranges::contains_subrange(r, word));
  });
  int other[] = {4, 5};
  each_two<level::forward, level::forward>(a, other, [](auto &&r, auto &&word) {
    CHECK(!ranges::contains_subrange(r, word));
  });
  CHECK(ranges::contains_subrange(a, a + 5, a, a)); // Nothing is everywhere.
  CHECK(ranges::contains_subrange(a, a, a, a));
  CHECK(!ranges::contains_subrange(a, a + 2, a, a + 3));
  CHECK(ranges::contains_subrange(a, other, is_same_way));
  item items[] = {{3, 'c'}, {4, 'a'}, {1, 'd'}};
  CHECK(ranges::contains_subrange(items, part, {}, &item::key));
  CHECK(!ranges::contains_subrange(part, items, {}, {}, &item::key));
}
CONSTEXPR_TEST(ranges_search, call_for_each) {
  int a[] = {3, 1, 4};
  each_range<level::input>(a, [&](auto &&r) {
    int sum = 0;
    auto [end, add] = ranges::for_each(r, [&sum](int x) { sum += x; });
    CHECK(place(end) == a + 3);
    add(10);
    CHECK_EQ(sum, 18);
  });
  kinds::each<level::input>([&](auto make) {
    int sum = 0;
    auto [end, add] =
        ranges::for_each_n(make(a + 0), 2, [&sum](int x) { sum += x; });
    CHECK(place(end) == a + 2);
    add(10);
    CHECK_EQ(sum, 14);
  });
  CHECK(ranges::for_each_n(a + 0, -1, [](int) {}).in == a);
  int sum = 0;
  ranges::for_each(a, [&sum](int x) { sum += x; }, hs::negate<>());
  ranges::for_each_n(a + 0, 1, [&sum](int x) { sum += x; }, hs::negate<>());
  CHECK_EQ(sum, -11);
  ranges::for_each(a, [](int &x) { ++x; });
  CHECK(kinds::holds(a, {4, 2, 5}));
  auto look = [](int) {};
  static_assert(
      hs::is_same_v<decltype(ranges::for_each(gone{a, {a + 3}}, look)),
                    ranges::for_each_result<ranges::dangling, decltype(look)>>);
  static_assert(
      hs::is_same_v<decltype(ranges::for_each_n(a + 0, 2, look)),
                    ranges::for_each_n_result<int *, decltype(look)>>);
}

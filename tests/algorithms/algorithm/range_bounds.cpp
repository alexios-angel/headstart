// needs: c++20
#include "algorithms/range_kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/bit.hpp>
#include <headstart/functional.hpp>
#include <headstart/utility.hpp>

namespace hs = headstart;
namespace ranges = headstart::ranges;
using hs::detail::level;
using kinds::careful;
using kinds::each_range;
using kinds::gone;
using kinds::item;
using kinds::place;
using kinds::twins;

namespace {
/// Looks for a number in a range of these numbers in both ways, and compares
/// with what counting them says.
template <class R, hs::size_t N>
constexpr void check_number(R &&r, const int (&a)[N], int x) {
  const auto *const lower =
      a + ranges::count_if(a, [&](int y) { return y < x; });
  const auto *const upper = lower + ranges::count(a, x);
  CHECK(place(ranges::lower_bound(r, x)) == lower);
  CHECK(place(ranges::upper_bound(r, x)) == upper);
  CHECK(ranges::binary_search(r, x) == (lower != upper));
  const auto first = r.begin();
  CHECK(place(ranges::lower_bound(first, r.end(), x)) == lower);
  CHECK(place(ranges::upper_bound(first, r.end(), x)) == upper);
  CHECK(ranges::binary_search(first, r.end(), x) == (lower != upper));
}
} // namespace

CONSTEXPR_TEST(ranges_bounds, numbers) {
  const int a[] = {1, 3, 3, 3, 5, 8};
  each_range<level::forward>(a, [&](auto &&r) {
    for (int x = 0; x < 10; ++x) {
      check_number(r, a, x);
    }
  });
  CHECK(ranges::lower_bound(a, a, 3) == a && ranges::upper_bound(a, a, 3) == a);
  CHECK(!ranges::binary_search(a, a, 3));
  static_assert(hs::is_same_v<decltype(ranges::lower_bound(gone{}, 1)),
                              ranges::dangling>);
  static_assert(hs::is_same_v<decltype(ranges::upper_bound(gone{}, 1)),
                              ranges::dangling>);
  static_assert(
      hs::is_same_v<decltype(ranges::binary_search(gone{}, 1)), bool>);
}
// The answer is the same if it goes to one number after the other, so this
// counts how often it moves: twice for each time that it halves the range.
CONSTEXPR_TEST(ranges_bounds, jumps_where_no_tag_says_that_it_can) {
  for (const unsigned count : {1U, 2U, 3U, 1000U, 1024U, 1'000'000'000U}) {
    const int most = 2 * hs::bit_width(count);
    int moves = 0;
    const kinds::counter first{0, &moves};
    const kinds::counter last{static_cast<int>(count), &moves};
    const int x = static_cast<int>(count / 3 * 2);
    CHECK_EQ(*ranges::lower_bound(first, last, x), x);
    CHECK(hs::exchange(moves, 0) <= most);
    CHECK_EQ(*ranges::upper_bound(first, last, x), x + 1);
    CHECK(hs::exchange(moves, 0) <= most);
    CHECK(ranges::binary_search(first, last, x));
    CHECK(hs::exchange(moves, 0) <= most);
    const auto is_low = [&](int y) { return y < x; };
    CHECK_EQ(*ranges::partition_point(first, last, is_low), x);
    CHECK(hs::exchange(moves, 0) <= most);
    // This one searches on both sides of the first number that is equal.
    const auto same = ranges::equal_range(first, last, x);
    CHECK(*same.begin() == x && same.end() - same.begin() == 1);
    CHECK(moves <= 2 * most);
  }
}
CONSTEXPR_TEST(ranges_bounds, comparisons_and_projections) {
  const int down[] = {8, 5, 3, 3, 1};
  const ranges::greater greater;
  CHECK(ranges::lower_bound(down, 3, greater) == down + 2);
  CHECK(ranges::upper_bound(down, 3, greater) == down + 4);
  CHECK(ranges::binary_search(down, 8, greater));
  CHECK(!ranges::binary_search(down, 4, greater));
  // The projection is for the elements only, not for the value.
  const item items[] = {{1, 'a'}, {2, 'b'}, {2, 'c'}, {4, 'd'}};
  CHECK(ranges::lower_bound(items, 2, {}, &item::key)->name == 'b');
  CHECK(ranges::upper_bound(items, 2, {}, &item::key)->name == 'd');
  CHECK(ranges::binary_search(items, 4, {}, &item::key));
  CHECK(ranges::lower_bound(items, -2, greater, &item::negative)->name == 'b');
  CHECK(ranges::upper_bound(items, -2, greater, &item::negative)->name == 'd');
  CHECK(!ranges::binary_search(items, -3, greater, &item::negative));
  // The value may be written as what a projection gives.
  const careful names[] = {1, 2, 5};
  CHECK(ranges::lower_bound(names, 2, {}, &careful::value) == names + 1);
  CHECK(ranges::lower_bound(names, {2}, ranges::less(), &careful::value) ==
        names + 1);
  int left[] = {1, 2, 2, 3};
  int right[] = {4, 5, 6, 7};
  using pairs = twins<int, int>;
  const pairs both{left, right, 4};
  CHECK(ranges::lower_bound(both, pairs::both{2, 0}).a == left + 1);
  CHECK(ranges::upper_bound(both, pairs::both{2, 0}).a == left + 3);
  CHECK(ranges::binary_search(both, pairs::both{3, 0}));
}

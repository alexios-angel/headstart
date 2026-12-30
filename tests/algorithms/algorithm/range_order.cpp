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
using kinds::has_all_of;
using kinds::holds;
using kinds::item;
using kinds::place;
using kinds::stop;
using kinds::traced;
using kinds::twins;

namespace {
/// Gives numbers of 32 bits that look random.
struct generator {
  using result_type = unsigned;
  kinds::dice d;
  static constexpr unsigned min() { return 0; }
  static constexpr unsigned max() { return 0xFFFFFFFFU; }
  constexpr unsigned operator()() {
    const auto high = static_cast<unsigned>(d.below(0x10000));
    return (high << 16U) | static_cast<unsigned>(d.below(0x10000));
  }
};
} // namespace

CONSTEXPR_TEST(ranges_order, reverse) {
  int a[] = {1, 2, 3, 4, 5};
  bool is_forth = false;
  each_range<level::bidirectional>(a, [&](auto &&r) {
    CHECK(place(ranges::reverse(r)) == a + 5);
    CHECK(is_forth ? holds(a, {1, 2, 3, 4, 5}) : holds(a, {5, 4, 3, 2, 1}));
    is_forth = !is_forth;
  });
  CHECK(ranges::reverse(a, a) == a && ranges::reverse(a, a + 1) == a + 1);
  int left[] = {1, 2, 3};
  int right[] = {4, 5, 6};
  ranges::reverse(twins<int, int>{left, right, 3});
  CHECK(holds(left, {3, 2, 1}) && holds(right, {6, 5, 4}));
  // Each iterator exchanges two elements in its own way.
  traced b[] = {1, 2, 3};
  using walker = kinds::walker<traced, hs::bidirectional_iterator_tag>;
  CHECK(ranges::reverse(walker{b}, stop<traced>{b + 3}).place == b + 3);
  CHECK(holds(b, {3, 2, 1}));
  CHECK(b[0].swaps == 1 && b[1].swaps == 0 && b[2].swaps == 1);
  static_assert(
      hs::is_same_v<decltype(ranges::reverse(gone{})), ranges::dangling>);
}
CONSTEXPR_TEST(ranges_order, shuffle) {
  generator random;
  int before[20] = {};
  ranges::generate(before, [n = 0]() mutable { return n++; });
  int a[20] = {};
  each_range<level::random_access>(a, [&](auto &&r) {
    ranges::copy(before, a);
    CHECK(place(ranges::shuffle(r, random)) == a + 20);
    CHECK(has_all_of(a, before, 20) && !ranges::equal(a, before));
  });
  int other[20] = {};
  ranges::copy(a, other);
  ranges::shuffle(twins<int, int>{a, other, 20}, generator());
  CHECK(ranges::equal(a, other) && has_all_of(a, before, 20));
  CHECK(ranges::shuffle(a, a, random) == a);
  static_assert(hs::is_same_v<decltype(ranges::shuffle(gone{}, random)),
                              ranges::dangling>);
}
CONSTEXPR_TEST(ranges_order, permutations) {
  int a[] = {1, 2, 2, 3};
  each_range<level::bidirectional>(a, [&](auto &&r) {
    int before[4] = {};
    ranges::copy(a, before);
    int count = 1;
    while (ranges::next_permutation(r).found) {
      CHECK(ranges::lexicographical_compare(before, a));
      ranges::copy(a, before);
      ++count;
    }
    // After the last one of the twelve orders comes the first one again.
    CHECK(count == 12 && holds(a, {1, 2, 2, 3}));
    const auto [in, found] = ranges::prev_permutation(r);
    CHECK(place(in) == a + 4 && !found && holds(a, {3, 2, 2, 1}));
    CHECK(ranges::prev_permutation(r).found && holds(a, {3, 2, 1, 2}));
    CHECK(ranges::next_permutation(r).found &&
          !ranges::next_permutation(r).found);
  });
  CHECK(!ranges::next_permutation(a, a).found);
  CHECK(!ranges::prev_permutation(a, a + 1).found);
  CHECK(ranges::next_permutation(a, a + 1).in == a + 1);
  static_assert(
      hs::is_same_v<decltype(ranges::next_permutation(gone{})),
                    ranges::next_permutation_result<ranges::dangling>>);
  static_assert(
      hs::is_same_v<decltype(ranges::prev_permutation(gone{})),
                    ranges::prev_permutation_result<ranges::dangling>>);
}
CONSTEXPR_TEST(ranges_order, permutations_with_a_comparison) {
  int a[] = {3, 2, 1};
  CHECK(ranges::next_permutation(a, ranges::greater()).found);
  CHECK(holds(a, {3, 1, 2}));
  CHECK(ranges::prev_permutation(a, ranges::greater()).found);
  CHECK(!ranges::prev_permutation(a, ranges::greater()).found);
  CHECK(holds(a, {1, 2, 3}));
  item items[] = {{1, 'a'}, {2, 'b'}, {3, 'c'}};
  CHECK(ranges::next_permutation(items, {}, &item::key).found);
  CHECK(items[1].name == 'c' && items[2].name == 'b');
  CHECK(!ranges::next_permutation(items, {}, &item::negative).found ||
        items[0].name == 'a');
  int left[] = {1, 2, 3};
  int right[] = {1, 2, 3};
  const twins<int, int> both{left, right, 3};
  CHECK(ranges::next_permutation(both).found && holds(left, {1, 3, 2}));
  CHECK(ranges::prev_permutation(both).found && holds(right, {1, 2, 3}));
  careful c[] = {1, 2, 3};
  CHECK(!ranges::prev_permutation(c, {}, &careful::value).found);
  CHECK(holds(c, {3, 2, 1}));
}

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
/// An iterator whose own types say nothing useful about how far away two of
/// them are. Only incrementable_traits does.
struct odd {
  struct unknown {};
  using value_type = int;
  using difference_type = unknown;
  using reference = int &;
  using pointer = int *;
  using iterator_category = hs::forward_iterator_tag;

  int *at = nullptr;
  constexpr int &operator*() const { return *at; }
  constexpr odd &operator++() {
    ++at;
    return *this;
  }
  constexpr odd operator++(int) { return {at++}; }
  friend constexpr bool operator==(odd, odd) = default;
};
} // namespace
template <> struct hs::incrementable_traits<odd> {
  using difference_type = hs::ptrdiff_t;
};

namespace {
/// Whether an algorithm gave the part between two places.
template <class It, class T>
constexpr bool is_part(const ranges::subrange<It> &part, T *first, T *last) {
  return place(part.begin()) == first && place(part.end()) == last;
}
constexpr bool is_odd(int x) { return x % 2 != 0; }

/// Calls an algorithm with the numbers from 1 to 7 in ranges of each kind, and
/// in a range whose elements are pairs of places. It has to give the part from
/// one place to another.
template <level Least = level::forward, class Algorithm, class Question>
constexpr void check_move(int first, int last, Algorithm change,
                          Question is_right) {
  const int before[] = {1, 2, 3, 4, 5, 6, 7};
  int a[7] = {};
  each_range<Least>(a, [&](auto &&r) {
    ranges::copy(before, a);
    CHECK(is_part(change(r), a + first, a + last));
    CHECK(is_right(a));
  });
  int other[7] = {};
  ranges::copy(before, a);
  ranges::copy(before, other);
  const twins<int, int> both{a, other, 7};
  const auto part = change(both);
  CHECK(part.begin().a == a + first && part.end().a == a + last);
  CHECK(is_right(a) && is_right(other));
}
/// A test of a number or of a pair of them.
struct passes_odd {
  constexpr bool operator()(int x) const { return is_odd(x); }
  constexpr bool operator()(const twins<int, int>::both &x) const {
    return is_odd(x.a);
  }
};
} // namespace

CONSTEXPR_TEST(ranges_moves, partition) {
  const auto is_split = [](const int (&a)[7]) {
    return ranges::is_partitioned(a, is_odd) &&
           has_all_of(a, {1, 2, 3, 4, 5, 6, 7}, 7);
  };
  check_move(
      4, 7, [](auto &&r) { return ranges::partition(r, passes_odd()); },
      is_split);
  check_move<level::bidirectional>(
      4, 7, [](auto &&r) { return ranges::stable_partition(r, passes_odd()); },
      [](const int (&a)[7]) { return holds(a, {1, 3, 5, 7, 2, 4, 6}); });
  item items[] = {{2, 'a'}, {1, 'b'}, {4, 'c'}, {3, 'd'}};
  CHECK(ranges::stable_partition(items, is_odd, &item::negative).size() == 2);
  CHECK(items[1].name == 'd' && items[2].name == 'a' && items[3].name == 'c');
  CHECK(ranges::partition(
            items, [](int x) { return x > 9; }, &item::key)
            .size() == 4);
  int a[] = {1, 2};
  CHECK(is_part(ranges::partition(a, a, is_odd), a, a));
  CHECK(is_part(ranges::stable_partition(a, a, is_odd), a, a));
  static_assert(hs::is_same_v<decltype(ranges::partition(gone{}, is_odd)),
                              ranges::dangling>);
  static_assert(
      hs::is_same_v<decltype(ranges::stable_partition(gone{}, is_odd)),
                    ranges::dangling>);
}
CONSTEXPR_TEST(ranges_moves, remove) {
  const auto keeps_even = [](const int (&a)[7]) {
    return a[0] == 2 && a[1] == 4 && a[2] == 6;
  };
  check_move(
      3, 7, [](auto &&r) { return ranges::remove_if(r, passes_odd()); },
      keeps_even);
  const int threes[] = {3, 1, 3, 3, 2};
  int a[5] = {};
  each_range<level::forward>(a, [&](auto &&r) {
    ranges::copy(threes, a);
    CHECK(is_part(ranges::remove(r, 3), a + 2, a + 5) && a[0] == 1 &&
          a[1] == 2);
  });
  // The value may be one of the elements that move.
  int b[] = {1, 2, 1, 3, 1};
  CHECK(is_part(ranges::remove(b, b[0]), b + 2, b + 5) && b[1] == 3);
  item items[] = {{2, 'a'}, {1, 'b'}, {2, 'c'}, {3, 'd'}};
  CHECK(ranges::remove(items, -2, &item::negative).size() == 2);
  CHECK(items[0].name == 'b' && items[1].name == 'd');
  careful c[] = {1, 2, 3};
  CHECK(ranges::remove_if(c, is_odd, &careful::value).size() == 2);
  CHECK(c[0] == careful(2) && ranges::remove(c, c, careful(1)).empty());
  static_assert(
      hs::is_same_v<decltype(ranges::remove(gone{}, 1)), ranges::dangling>);
}
CONSTEXPR_TEST(ranges_moves, unique) {
  const int repeated[] = {1, 1, 2, 3, 3, 3, 1};
  int a[7] = {};
  each_range<level::forward>(a, [&](auto &&r) {
    ranges::copy(repeated, a);
    CHECK(is_part(ranges::unique(r), a + 4, a + 7));
    CHECK(a[0] == 1 && a[1] == 2 && a[2] == 3 && a[3] == 1);
  });
  int left[] = {1, 1, 2, 2};
  int right[] = {3, 4, 5, 6};
  CHECK(ranges::unique(twins<int, int>{left, right, 4}.begin(),
                       twins<int, int>{left, right, 4}.end())
            .size() == 2);
  CHECK(left[1] == 2 && right[0] == 3 && right[1] == 5);
  item items[] = {{1, 'a'}, {1, 'b'}, {2, 'c'}, {2, 'd'}};
  const auto same = [](int x, int y) {
    return kinds::amount{x == y ? 1 : 0} == 1;
  };
  CHECK(ranges::unique(items, same, &item::key).size() == 2);
  CHECK(items[0].name == 'a' && items[1].name == 'c');
  CHECK(ranges::unique(a, a).empty() && ranges::unique(a, a + 1).empty());
  static_assert(
      hs::is_same_v<decltype(ranges::unique(gone{})), ranges::dangling>);
}
CONSTEXPR_TEST(ranges_moves, rotate) {
  check_move(
      4, 7,
      [](auto &&r) {
        return ranges::rotate(r, ranges::next(ranges::begin(r), 3));
      },
      [](const int (&a)[7]) { return holds(a, {4, 5, 6, 7, 1, 2, 3}); });
  int a[] = {1, 2, 3};
  CHECK(is_part(ranges::rotate(a, a, a + 3), a + 3, a + 3));
  CHECK(is_part(ranges::rotate(a, a + 3, a + 3), a, a + 3));
  CHECK(holds(a, {1, 2, 3}));
  static_assert(
      hs::is_same_v<decltype(ranges::rotate(gone{}, a)), ranges::dangling>);
}
CONSTEXPR_TEST(ranges_moves, shift) {
  check_move(
      0, 5, [](auto &&r) { return ranges::shift_left(r, 2); },
      [](const int (&a)[7]) { return a[0] == 3 && a[4] == 7; });
  check_move(
      2, 7, [](auto &&r) { return ranges::shift_right(r, 2); },
      [](const int (&a)[7]) { return a[2] == 1 && a[6] == 5; });
  // Nothing moves if nothing would be left, or if the way is nothing.
  int a[] = {1, 2, 3};
  each_range<level::forward>(a, [&](auto &&r) {
    CHECK(is_part(ranges::shift_left(r, 3), a, a));
    CHECK(is_part(ranges::shift_right(r, 4), a + 3, a + 3));
    CHECK(is_part(ranges::shift_left(r, 0), a, a + 3));
    CHECK(is_part(ranges::shift_right(r, 0), a, a + 3));
    CHECK(holds(a, {1, 2, 3}));
  });
  static_assert(
      hs::is_same_v<decltype(ranges::shift_left(gone{}, 1)), ranges::dangling>);
}
CONSTEXPR_TEST(ranges_moves, elements_with_ways_of_their_own) {
  using walker = kinds::walker<traced, hs::forward_iterator_tag>;
  traced a[] = {1, 2, 3, 4};
  CHECK(is_part(
      ranges::remove_if(walker{a}, stop<traced>{a + 4}, is_odd, &traced::value),
      a + 2, a + 4));
  CHECK(a[0].moves == 1 && a[1].moves == 1 && a[1].value == 4);
  traced b[] = {1, 2, 3};
  ranges::rotate(walker{b}, walker{b + 1}, walker{b + 3});
  CHECK(holds(b, {2, 3, 1}) && b[2].swaps == 2);
}
CONSTEXPR_TEST(ranges_moves, iterators_that_only_new_traits_know) {
  int a[] = {1, 2, 2, 3, 5};
  const odd first{a};
  const odd last{a + 5};
  CHECK(ranges::lower_bound(first, last, 2).at == a + 1);
  CHECK(ranges::equal_range(first, last, 2).end().at == a + 3);
  CHECK(ranges::search_n(first, last, 2, 2).begin().at == a + 1);
  CHECK(ranges::unique(first, last).begin().at == a + 4);
  CHECK(ranges::shift_left(first, last, 1).end().at == a + 4 && a[0] == 2);
  CHECK(ranges::shift_right(first, last, 1).begin().at == a + 1 && a[1] == 2);
  CHECK(ranges::rotate(first, odd{a + 1}, last).begin().at == a + 4);
  CHECK(ranges::partition(first, last, is_odd).begin().at <= a + 5);
}

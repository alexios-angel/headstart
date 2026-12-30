// needs: c++20
#include "algorithms/range_kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/functional.hpp>

namespace hs = headstart;
namespace ranges = headstart::ranges;
using hs::detail::level;
using kinds::careful;
using kinds::dice;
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
/// Fills an array with numbers that look random, and another one like it.
template <class T, hs::size_t N>
constexpr void fill_both(T (&a)[N], T (&b)[N], int end) {
  dice d;
  for (hs::size_t i = 0; i < N; ++i) {
    const int number = d.below(end);
    a[i] = T(number);
    b[i] = T(number);
  }
}
/// Calls an algorithm with ranges of each kind, with a projection, and with a
/// range whose elements are pairs of places. Then asks whether the elements are
/// in the right order.
template <int count = 40, level Least = level::random_access, class Algorithm,
          class Question>
constexpr void check_order(Algorithm change, Question is_right) {
  int before[count] = {};
  int a[count] = {};
  each_range<Least>(a, [&](auto &&r) {
    fill_both(a, before, 50);
    CHECK(place(change(r)) == a + count);
    CHECK(is_right(a) && has_all_of(a, before, count));
  });
  careful c[count] = {};
  careful c_before[count] = {};
  fill_both(c, c_before, 50);
  CHECK(change(c, &careful::value) == c + count);
  CHECK(is_right(c, &careful::value) && has_all_of(c, c_before, count));
  // The two arrays stay as one.
  int other[count] = {};
  fill_both(a, other, 50);
  change(twins<int, int>{a, other, count});
  CHECK(ranges::equal(a, other) && is_right(a));
}
/// The same for (first, middle, last), with several places for the middle.
constexpr int few = 24;
template <level Least = level::random_access, class Algorithm, class Question>
constexpr void check_middle(Algorithm change, Question is_right) {
  for (const int middle : {0, 1, 11, few}) {
    check_order<few, Least>(
        [&](auto &&r, auto... by) {
          auto at = ranges::next(ranges::begin(r), middle);
          return change(r, at, by...);
        },
        [&](auto &r, auto... by) { return is_right(r, middle, by...); });
  }
}
/// Whether the elements before a place are in order, and none behind it is
/// less than one of them.
struct has_front {
  template <class T, class By = hs::identity>
  constexpr bool operator()(T (&all)[few], int middle, By by = {}) const {
    const auto is_misplaced = [&](T &x) {
      return hs::invoke(by, x) < hs::invoke(by, all[middle - 1]);
    };
    return ranges::is_sorted(all, all + middle, {}, by) &&
           (middle == 0 ||
            ranges::none_of(all + middle, all + few, is_misplaced));
  }
};
} // namespace

CONSTEXPR_TEST(ranges_sort, all_elements) {
  check_order(
      [](auto &&r, auto... by) { return ranges::sort(r, {}, by...); },
      [](auto &r, auto... by) { return ranges::is_sorted(r, {}, by...); });
  check_order(
      [](auto &&r, auto... by) {
        return ranges::sort(r, ranges::greater(), by...);
      },
      [](auto &r, auto... by) {
        return ranges::is_sorted(r, ranges::greater(), by...);
      });
  check_order(
      [](auto &&r, auto... by) { return ranges::stable_sort(r, {}, by...); },
      [](auto &r, auto... by) { return ranges::is_sorted(r, {}, by...); });
}
CONSTEXPR_TEST(ranges_sort, heaps) {
  check_order(
      [](auto &&r, auto... by) { return ranges::make_heap(r, {}, by...); },
      [](auto &r, auto... by) { return ranges::is_heap(r, {}, by...); });
  check_order(
      [](auto &&r, auto... by) {
        ranges::make_heap(r, {}, by...);
        return ranges::sort_heap(r, {}, by...);
      },
      [](auto &r, auto... by) { return ranges::is_sorted(r, {}, by...); });
  // The largest one goes to the end and comes back.
  check_order(
      [](auto &&r, auto... by) {
        ranges::make_heap(r, {}, by...);
        ranges::pop_heap(r, {}, by...);
        return ranges::push_heap(r, {}, by...);
      },
      [](auto &r, auto... by) { return ranges::is_heap(r, {}, by...); });
  int a[] = {1, 5, 3};
  CHECK(ranges::push_heap(a + 0, a + 2) == a + 2 && holds(a, {5, 1, 3}));
  CHECK(ranges::pop_heap(a + 0, a + 2) == a + 2 && holds(a, {1, 5, 3}));
}
CONSTEXPR_TEST(ranges_sort, a_part_of_them) {
  check_middle(
      [](auto &&r, auto at, auto... by) {
        return ranges::partial_sort(r, at, {}, by...);
      },
      has_front());
  check_middle([](auto &&r, auto at,
                  auto... by) { return ranges::nth_element(r, at, {}, by...); },
               [](auto &r, int nth, auto... by) {
                 if (nth == few) {
                   return true;
                 }
                 ranges::sort(r, r + nth, {}, by...);
                 return has_front()(r, nth + 1, by...);
               });
  check_middle<level::bidirectional>(
      [](auto &&r, auto at, auto... by) {
        const auto first = ranges::begin(r);
        for (auto it = first; it != at; ++it) {
          ranges::inplace_merge(first, it, ranges::next(it), {}, by...);
        }
        for (auto it = at; it != ranges::end(r); ++it) {
          ranges::inplace_merge(at, it, ranges::next(it), {}, by...);
        }
        return ranges::inplace_merge(r, at, {}, by...);
      },
      [](auto &r, int, auto... by) { return ranges::is_sorted(r, {}, by...); });
}
CONSTEXPR_TEST(ranges_sort, copies_of_the_smallest) {
  int a[] = {5, 2, 8, 1, 9, 2, 7};
  each_range<level::input>(a, [&](auto &&r) {
    int b[] = {0, 0, 0, 6};
    const auto [in, out] =
        ranges::partial_sort_copy(r.begin(), r.end(), b, b + 3);
    CHECK(place(in) == a + 7 && out == b + 3 && holds(b, {1, 2, 2, 6}));
  });
  int b[9] = {};
  each_range<level::random_access>(b, [&](auto &&to) {
    ranges::fill(b, 6);
    const auto [in, out] = ranges::partial_sort_copy(a, to, ranges::greater());
    CHECK(in == a + 7 && place(out) == b + 7);
    CHECK(holds(b, {9, 8, 7, 5, 2, 2, 1, 6, 6}));
  });
  // No room, or nothing to copy.
  each_range<level::input>(a, [&](auto &&r) {
    const auto [in, out] = ranges::partial_sort_copy(r.begin(), r.end(), b, b);
    CHECK(place(in) == a + 7 && out == b && b[0] == 9);
  });
  CHECK(ranges::partial_sort_copy(a, a, b, b + 9).out == b && b[0] == 9);
  // Each side has its own projection.
  const item items[] = {{3, 'c'}, {1, 'a'}, {2, 'b'}};
  careful smallest[2] = {};
  const auto made = [](const careful &x) { return -x.value; };
  struct source {
    item value;
    constexpr operator careful() const { return careful(value.key); }
  };
  const source sources[] = {{items[0]}, {items[1]}, {items[2]}};
  ranges::partial_sort_copy(
      sources, smallest, {}, [](const source &x) { return x.value.negative(); },
      made);
  CHECK(holds(smallest, {3, 2}));
  // The copies are pairs of places.
  int left[3] = {};
  int right[3] = {};
  ranges::partial_sort_copy(twins<int, int>{a, a, 7},
                            twins<int, int>{left, right, 3});
  CHECK(holds(left, {1, 2, 2}) && holds(right, {1, 2, 2}));
  static_assert(
      hs::is_same_v<decltype(ranges::partial_sort_copy(gone{}, gone{})),
                    ranges::partial_sort_copy_result<ranges::dangling,
                                                     ranges::dangling>>);
}
CONSTEXPR_TEST(ranges_sort, equal_elements_stay_in_order) {
  const auto goes_up = [](const item &a, const item &b) {
    return a.key == b.key ? a.name < b.name : a.key < b.key;
  };
  item a[] = {{2, 'a'}, {1, 'b'}, {2, 'c'}, {1, 'd'}, {0, 'e'}, {2, 'f'}};
  ranges::stable_sort(a, {}, &item::key);
  CHECK(ranges::is_sorted(a, goes_up));
  ranges::stable_sort(a, {}, &item::negative);
  CHECK(a[0].name == 'a' && a[2].name == 'f' && a[3].name == 'b');
  item b[] = {{1, 'a'}, {2, 'b'}, {2, 'c'}, {1, 'd'}, {2, 'e'}};
  each_range<level::bidirectional>(b, [&](auto &&r) {
    const item before[] = {{1, 'a'}, {2, 'b'}, {2, 'c'}, {1, 'd'}, {2, 'e'}};
    ranges::copy(before, b);
    ranges::inplace_merge(r, ranges::next(r.begin(), 3), {}, &item::key);
    CHECK(b[1].name == 'd' && b[2].name == 'b' && b[4].name == 'e');
  });
}
CONSTEXPR_TEST(ranges_sort, elements_with_ways_of_their_own) {
  traced a[] = {4, 2, 5, 1, 3};
  using walker = kinds::walker<traced, hs::random_access_iterator_tag>;
  ranges::sort(walker{a}, walker{a + 5});
  CHECK(holds(a, {1, 2, 3, 4, 5}));
  CHECK(a[0].moves > 0 && a[2].moves > 0 && a[4].moves > 0);
  // reverse_iterator does what the iterator inside does.
  ranges::sort(hs::reverse_iterator(a + 5), hs::reverse_iterator(a + 0));
  CHECK(holds(a, {5, 4, 3, 2, 1}));
  traced b[] = {1, 2, 3};
  ranges::sort(hs::reverse_iterator(walker{b + 3}),
               hs::reverse_iterator(walker{b}));
  CHECK(holds(b, {3, 2, 1}) && b[0].moves + b[0].swaps > 0);
}
CONSTEXPR_TEST(ranges_sort, calls_as_they_may_be) {
  // Neither has to take an element that is const.
  int a[] = {3, 1, 2, 5, 4, 9, 7, 8, 6, 0};
  const auto wants_less = [](int &x, int &y) { return x < y; };
  const auto same = [](int &x) -> int & { return x; };
  ranges::sort(a, wants_less, same);
  CHECK(holds(a, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9}));
  ranges::stable_sort(a, ranges::greater(), same);
  CHECK(holds(a, {9, 8, 7, 6, 5, 4, 3, 2, 1, 0}));
  // No element at all, and one.
  CHECK(ranges::sort(a, a) == a && ranges::sort(a, a + 1) == a + 1);
  CHECK(ranges::stable_sort(a, a) == a && ranges::make_heap(a, a) == a);
  CHECK(ranges::partial_sort(a, a, a) == a &&
        ranges::nth_element(a, a, a) == a);
  CHECK(ranges::inplace_merge(a, a, a) == a && a[0] == 9);
  static_assert(
      hs::is_same_v<decltype(ranges::sort(gone{})), ranges::dangling>);
  static_assert(hs::is_same_v<decltype(ranges::nth_element(gone{}, a)),
                              ranges::dangling>);
}

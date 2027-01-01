// needs: c++20
#include "algorithms/range_kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/functional.hpp>
#include <headstart/ranges.hpp>

namespace hs = headstart;
namespace ranges = headstart::ranges;
using hs::detail::level;
using kinds::each_two;
using kinds::gone;
using kinds::holds;
using kinds::item;
using kinds::place;
using kinds::sink;

namespace {
constexpr int whole(int x) { return x / 10; }

/// Calls an algorithm with two sorted arrays as ranges of each kind. Checks
/// what it writes and that it goes to the end of both.
template <hs::size_t N, hs::size_t M, class Algorithm>
constexpr void check_two(int (&a)[N], int (&b)[M],
                         std::initializer_list<int> wanted, Algorithm join) {
  each_two<level::input, level::input>(a, b, [&](auto &&r, auto &&other) {
    int c[N + M + 1] = {};
    const auto [in1, in2, out] = join(r, other, sink<int>(c));
    CHECK(place(in1) == a + N && place(in2) == b + M);
    CHECK(place(out) == c + wanted.size() && c[wanted.size()] == 0);
    CHECK(ranges::equal(c, c + wanted.size(), wanted.begin(), wanted.end()));
  });
}
} // namespace

CONSTEXPR_TEST(ranges_merge, two_in_one_order) {
  int a[] = {11, 21, 22, 40};
  int b[] = {12, 20, 30};
  check_two(a, b, {11, 12, 20, 21, 22, 30, 40},
            [](auto &&r, auto &&other, auto to) {
              return ranges::merge(r, other, static_cast<decltype(to) &&>(to));
            });
  // Of equal ones, those of the first range come first.
  check_two(a, b, {11, 12, 21, 22, 20, 30, 40},
            [](auto &&r, auto &&other, auto to) {
              return ranges::merge(r, other, static_cast<decltype(to) &&>(to),
                                   {}, whole, whole);
            });
  int c[7] = {};
  CHECK(ranges::merge(a, a + 4, b, b, c).out == c + 4 && c[3] == 40);
  CHECK(ranges::merge(a, a, b, b + 3, c).out == c + 3 && c[0] == 12);
  // Each range has its own projection.
  const item items[] = {{5, 'e'}, {3, 'c'}};
  const item others[] = {{-4, 'd'}, {-1, 'a'}};
  item all[4] = {};
  ranges::merge(items, others, all, ranges::greater(), &item::key,
                &item::negative);
  CHECK(all[0].name == 'e' && all[1].name == 'd' && all[3].name == 'a');
  static_assert(
      hs::is_same_v<
          decltype(ranges::merge(gone{}, gone{}, c)),
          ranges::merge_result<ranges::dangling, ranges::dangling, int *>>);
}
CONSTEXPR_TEST(ranges_merge, two_as_sets) {
  int a[] = {1, 2, 2, 3, 5};
  int b[] = {2, 3, 3, 4};
  check_two(a, b, {1, 2, 2, 3, 3, 4, 5}, [](auto &&r, auto &&other, auto to) {
    return ranges::set_union(r, other, static_cast<decltype(to) &&>(to));
  });
  check_two(a, b, {2, 3}, [](auto &&r, auto &&other, auto to) {
    return ranges::set_intersection(r, other, static_cast<decltype(to) &&>(to));
  });
  check_two(a, b, {1, 2, 3, 4, 5}, [](auto &&r, auto &&other, auto to) {
    return ranges::set_symmetric_difference(r, other,
                                            static_cast<decltype(to) &&>(to));
  });
  each_two<level::input, level::input>(a, b, [&](auto &&r, auto &&other) {
    int c[4] = {};
    const auto [in, out] = ranges::set_difference(r, other, sink<int>(c));
    CHECK(place(in) == a + 5 && place(out) == c + 3 && holds(c, {1, 2, 5, 0}));
  });
}
CONSTEXPR_TEST(ranges_merge, sets_without_elements) {
  int a[] = {1, 2};
  int c[3] = {};
  CHECK(ranges::set_union(a, a, a, a + 2, c).out == c + 2 && c[1] == 2);
  CHECK(ranges::set_union(a, a + 2, a, a, c).out == c + 2);
  CHECK(ranges::set_intersection(a, a + 2, a, a, c).in1 == a + 2);
  CHECK(ranges::set_intersection(a, a, a, a + 2, c).in2 == a + 2);
  CHECK(ranges::set_difference(a, a + 2, a, a, c).out == c + 2);
  CHECK(ranges::set_difference(a, a, a, a + 2, c).out == c);
  CHECK(ranges::set_symmetric_difference(a, a, a, a + 2, c).out == c + 2);
  CHECK(ranges::set_symmetric_difference(a, a, a, a, c).out == c);
}
CONSTEXPR_TEST(ranges_merge, sets_by_a_projection) {
  const item a[] = {{1, 'a'}, {2, 'b'}, {4, 'd'}};
  const item b[] = {{-2, 'x'}, {-3, 'y'}};
  // What is in both comes from the first range.
  const auto check = [&](auto join, std::initializer_list<char> names) {
    item c[5] = {};
    const auto end = join(a, b, c, {}, &item::key, &item::negative).out;
    CHECK(ranges::equal(c, end, names.begin(), names.end(), {}, &item::name));
  };
  check(ranges::set_union, {'a', 'b', 'y', 'd'});
  check(ranges::set_intersection, {'b'});
  check(ranges::set_difference, {'a', 'd'});
  check(ranges::set_symmetric_difference, {'a', 'y', 'd'});
}
CONSTEXPR_TEST(ranges_merge, sets_that_are_gone) {
  using hs::is_same_v;
  using ranges::dangling;
  int c[1] = {};
  static_assert(is_same_v<decltype(ranges::set_union(gone{}, c, c)),
                          ranges::set_union_result<dangling, int *, int *>>);
  static_assert(
      is_same_v<decltype(ranges::set_intersection(c, gone{}, c)),
                ranges::set_intersection_result<int *, dangling, int *>>);
  static_assert(is_same_v<decltype(ranges::set_difference(gone{}, c, c)),
                          ranges::set_difference_result<dangling, int *>>);
  static_assert(
      is_same_v<
          decltype(ranges::set_symmetric_difference(gone{}, c, c)),
          ranges::set_symmetric_difference_result<dangling, int *, int *>>);
  CHECK(ranges::set_difference(gone{c, {c}}, c, c).out == c);
}

namespace {
/// An element that is only its own number. So a row of any length needs no
/// memory, and if it is in order, nothing in it may ever change.
struct own_number {
  long long number;
  friend constexpr bool operator<(own_number a, own_number b) {
    return a.number < b.number;
  }
  friend constexpr void swap(own_number a, own_number b) {
    CHECK_EQ(a.number, b.number);
  }
};
} // namespace
// A size_t with 32 bits can't say how many these are. It would say 3, and get
// memory for so many.
CONSTEXPR_TEST(ranges_merge, more_in_place_than_a_size_can_say) {
  if constexpr (sizeof(hs::size_t) < sizeof(long long)) {
    constexpr long long left = 1LL << 36U;
    constexpr long long right = (1LL << 32U) + 3;
    const auto row =
        hs::views::iota(0LL, left + right) |
        hs::views::transform([](long long i) { return own_number{i}; });
    hs::inplace_merge(row.begin(), row.begin() + left, row.end());
  }
  const hs::detail::room_for<char> room{nullptr, 3};
  CHECK(room.is_enough_for(3LL));
  CHECK(!room.is_enough_for((1LL << 32U) + 3));
}

// needs: c++20
#include "algorithms/range_kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/functional.hpp>
#include <headstart/iterator.hpp>

namespace hs = headstart;
namespace ranges = headstart::ranges;
using hs::detail::level;
using kinds::careful;
using kinds::each_range;
using kinds::gone;
using kinds::holds;
using kinds::item;
using kinds::place;
using kinds::sink;

namespace {
constexpr bool is_even(int x) { return x % 2 == 0; }
constexpr int half(int x) { return x / 2; }

/// Calls an algorithm with an array as each kind of range, and with two places
/// to write to. Checks what it writes, that it writes no more than this, and
/// how far it says that it has come.
template <level Least, hs::size_t N, class Algorithm>
constexpr void check_copy(int (&a)[N], std::initializer_list<int> wanted,
                          Algorithm copy) {
  const auto check = [&](auto &&r, auto make) {
    int b[(2 * N) + 1] = {};
    const auto [in, out] = copy(r, make(b + 0));
    CHECK(place(in) == a + N && place(out) == b + wanted.size());
    CHECK(ranges::equal(b, b + wanted.size(), wanted.begin(), wanted.end()));
    CHECK_EQ(b[wanted.size()], 0);
  };
  each_range<Least>(
      a, [&](auto &&r) { check(r, [](int *to) { return sink<int>(to); }); });
  each_range<Least>(a, [&](auto &&r) { check(r, [](int *to) { return to; }); });
}

/// An iterator that has its own way to move an element away.
struct marking {
  using value_type = int;
  using difference_type = hs::ptrdiff_t;
  int *at = nullptr;
  constexpr int &operator*() const { return *at; }
  constexpr marking &operator++() {
    ++at;
    return *this;
  }
  constexpr marking operator++(int) { return {at++}; }
  constexpr marking &operator--() {
    --at;
    return *this;
  }
  constexpr marking operator--(int) { return {at--}; }
  friend constexpr bool operator==(marking, marking) = default;
  friend constexpr int iter_move(const marking &it) { return *it.at + 100; }
};
} // namespace

CONSTEXPR_TEST(ranges_copy, all_elements) {
  int a[] = {3, 1, 4, 1, 5};
  check_copy<level::input>(a, {3, 1, 4, 1, 5}, [](auto &&r, auto to) {
    return ranges::copy(r, static_cast<decltype(to) &&>(to));
  });
  // The new place may begin before the old one.
  CHECK(ranges::copy(a + 1, a + 5, a).out == a + 4);
  CHECK(holds(a, {1, 4, 1, 5, 5}));
  long wide[3] = {};
  CHECK(ranges::copy(a, a + 3, wide).out == wide + 3);
  CHECK(holds(wide, {1, 4, 1}));
  CHECK(ranges::copy(a, a, wide).out == wide);
  // An end that is no iterator, but says how far away it is.
  const auto [in, out] = ranges::copy(hs::counted_iterator<int *>(a + 3, 2),
                                      hs::default_sentinel, wide);
  CHECK(in.base() == a + 5 && in.count() == 0 && out == wide + 2);
  CHECK(holds(wide, {5, 5, 1}));
  static_assert(hs::is_same_v<decltype(ranges::copy(gone{}, a)),
                              ranges::copy_result<ranges::dangling, int *>>);
}
CONSTEXPR_TEST(ranges_copy, some_elements) {
  int a[] = {3, 1, 4, 1, 5};
  int b[4] = {};
  kinds::each<level::input>([&](auto make) {
    const auto [in, out] = ranges::copy_n(make(a + 0), 3, sink<int>(b));
    CHECK(place(in) == a + 3 && place(out) == b + 3);
  });
  CHECK(holds(b, {3, 1, 4, 0}));
  CHECK(ranges::copy_n(a, 0, b).in == a && ranges::copy_n(a, -1, b).out == b);
  CHECK(place(ranges::copy_n(kinds::once<int>(a), -1, b).in) == a);
  const ranges::copy_n_result<int *, int *> end = ranges::copy_n(a + 3, 2, b);
  CHECK(end.in == a + 5 && end.out == b + 2);
  CHECK(holds(b, {1, 5, 4, 0}));
}
CONSTEXPR_TEST(ranges_copy, from_the_last_element) {
  int a[] = {3, 1, 4, 1, 5};
  each_range<level::bidirectional>(a, [&](auto &&r) {
    int b[6] = {};
    const auto [in, out] = ranges::copy_backward(r, b + 6);
    CHECK(place(in) == a + 5 && out == b + 1);
    CHECK(holds(b, {0, 3, 1, 4, 1, 5}));
  });
  // The new place may end behind the old one.
  CHECK(ranges::copy_backward(a, a + 4, a + 5).out == a + 1);
  CHECK(holds(a, {3, 3, 1, 4, 1}));
  static_assert(
      hs::is_same_v<decltype(ranges::copy_backward(gone{}, a)),
                    ranges::copy_backward_result<ranges::dangling, int *>>);
}
CONSTEXPR_TEST(ranges_copy, moved_elements) {
  int numbers[] = {3, 1, 4};
  check_copy<level::input>(numbers, {3, 1, 4}, [](auto &&r, auto to) {
    return ranges::move(r, static_cast<decltype(to) &&>(to));
  });
  careful a[] = {1, 2, 3};
  careful b[3] = {};
  CHECK(ranges::move(a, b).out == b + 3);
  CHECK(holds(b, {1, 2, 3}) && a[0].is_moved && a[2].is_moved);
  each_range<level::bidirectional>(b, [&](auto &&r) {
    careful c[4] = {};
    const auto [in, out] = ranges::move_backward(r, c + 4);
    CHECK(place(in) == b + 3 && out == c + 1 && b[1].is_moved);
    CHECK(holds(c, {0, 1, 2, 3}));
    ranges::copy(c + 1, c + 4, b);
  });
  CHECK(ranges::move(a, a, b).in == a);
  static_assert(hs::is_same_v<decltype(ranges::move(gone{}, numbers)),
                              ranges::move_result<ranges::dangling, int *>>);
  static_assert(
      hs::is_same_v<decltype(ranges::move_backward(gone{}, numbers)),
                    ranges::move_backward_result<ranges::dangling, int *>>);
}
CONSTEXPR_TEST(ranges_copy, moved_by_the_iterator) {
  int a[] = {1, 2, 3};
  int b[4] = {};
  CHECK(ranges::move(marking{a}, marking{a + 3}, b).out == b + 3);
  CHECK(holds(b, {101, 102, 103, 0}));
  CHECK(ranges::move_backward(marking{a}, marking{a + 2}, b + 4).out == b + 2);
  CHECK(holds(b, {101, 102, 101, 102}));
}
CONSTEXPR_TEST(ranges_copy, in_another_order) {
  int a[] = {3, 1, 4, 1, 5};
  check_copy<level::bidirectional>(a, {5, 1, 4, 1, 3}, [](auto &&r, auto to) {
    return ranges::reverse_copy(r, static_cast<decltype(to) &&>(to));
  });
  for (int middle = 0; middle <= 5; ++middle) {
    int b[6] = {};
    const auto [in, out] = ranges::rotate_copy(a, a + middle, sink<int>(b));
    CHECK(in == a + 5 && place(out) == b + 5 && b[5] == 0);
    CHECK(ranges::equal(b, b + 5 - middle, a + middle, a + 5));
    CHECK(ranges::equal(b + 5 - middle, b + 5, a, a + middle));
  }
  kinds::each<level::forward>([&](auto make) {
    int b[5] = {};
    const auto [in, out] = ranges::rotate_copy(make(a + 0), make(a + 2),
                                               kinds::stop<int>{a + 5}, b);
    CHECK(place(in) == a + 5 && out == b + 5 && holds(b, {4, 1, 5, 3, 1}));
  });
  static_assert(
      hs::is_same_v<decltype(ranges::reverse_copy(gone{}, a)),
                    ranges::reverse_copy_result<ranges::dangling, int *>>);
  static_assert(
      hs::is_same_v<decltype(ranges::rotate_copy(gone{}, a, a)),
                    ranges::rotate_copy_result<ranges::dangling, int *>>);
}
CONSTEXPR_TEST(ranges_copy, only_those_that_pass) {
  int a[] = {3, 2, 4, 1, 6};
  check_copy<level::input>(a, {2, 4, 6}, [](auto &&r, auto to) {
    return ranges::copy_if(r, static_cast<decltype(to) &&>(to), is_even);
  });
  check_copy<level::input>(a, {3, 1}, [](auto &&r, auto to) {
    return ranges::remove_copy_if(r, static_cast<decltype(to) &&>(to), is_even);
  });
  check_copy<level::input>(a, {3, 2, 1, 6}, [](auto &&r, auto to) {
    return ranges::remove_copy(r, static_cast<decltype(to) &&>(to), 4);
  });
  // Numbers that become the same one half: 2 and 3.
  check_copy<level::input>(a, {4, 1, 6}, [](auto &&r, auto to) {
    return ranges::remove_copy(r, static_cast<decltype(to) &&>(to), 1L, half);
  });
  int b[5] = {};
  CHECK(ranges::copy_if(a, b, is_even, half).out == b + 2);
  CHECK(b[0] == 4 && b[1] == 1);
  CHECK(ranges::remove_copy_if(a, a + 2, b, is_even, half).out == b + 2);
  static_assert(hs::is_same_v<decltype(ranges::copy_if(gone{}, a, is_even)),
                              ranges::copy_if_result<ranges::dangling, int *>>);
  static_assert(
      hs::is_same_v<decltype(ranges::remove_copy(gone{}, a, 1)),
                    ranges::remove_copy_result<ranges::dangling, int *>>);
  static_assert(
      hs::is_same_v<decltype(ranges::remove_copy_if(gone{}, a, is_even)),
                    ranges::remove_copy_if_result<ranges::dangling, int *>>);
}
CONSTEXPR_TEST(ranges_copy, with_new_values) {
  int a[] = {3, 2, 4, 1, 2};
  check_copy<level::input>(a, {3, 9, 4, 1, 9}, [](auto &&r, auto to) {
    return ranges::replace_copy(r, static_cast<decltype(to) &&>(to), 2, 9);
  });
  check_copy<level::input>(a, {3, 9, 9, 1, 9}, [](auto &&r, auto to) {
    return ranges::replace_copy_if(r, static_cast<decltype(to) &&>(to), is_even,
                                   9);
  });
  int b[5] = {};
  // The value may be of another type, and so may the one that is looked for.
  ranges::replace_copy(a, b, 1L, short{7}, half);
  CHECK(holds(b, {7, 7, 4, 1, 7}));
  ranges::replace_copy_if(a, a + 3, b, is_even, 8, half);
  CHECK(holds(b, {3, 2, 8, 1, 7}));
  item items[] = {{3, 'c'}, {1, 'a'}};
  item copies[2] = {};
  // Braces are enough for a new element.
  ranges::replace_copy(items, copies, 'a', {4, 'd'}, &item::name);
  CHECK(copies[0].name == 'c' && copies[1].key == 4);
  static_assert(
      hs::is_same_v<decltype(ranges::replace_copy(gone{}, a, 1, 2)),
                    ranges::replace_copy_result<ranges::dangling, int *>>);
  static_assert(
      hs::is_same_v<decltype(ranges::replace_copy_if(gone{}, a, is_even, 2)),
                    ranges::replace_copy_if_result<ranges::dangling, int *>>);
}
CONSTEXPR_TEST(ranges_copy, to_two_places) {
  int a[] = {3, 2, 4, 1, 6};
  each_range<level::input>(a, [&](auto &&r) {
    int even[4] = {};
    int odd[3] = {};
    const auto [in, out1, out2] =
        ranges::partition_copy(r, sink<int>(even), sink<int>(odd), is_even);
    CHECK(place(in) == a + 5);
    CHECK(place(out1) == even + 3 && place(out2) == odd + 2);
    CHECK(holds(even, {2, 4, 6, 0}) && holds(odd, {3, 1, 0}));
  });
  int b[5] = {};
  int c[5] = {};
  CHECK(ranges::partition_copy(a, b, c, is_even, half).out1 == b + 2);
  static_assert(hs::is_same_v<
                decltype(ranges::partition_copy(gone{}, b, c, is_even)),
                ranges::partition_copy_result<ranges::dangling, int *, int *>>);
}
CONSTEXPR_TEST(ranges_copy, first_of_equal_ones) {
  int a[] = {2, 2, 3, 2, 5, 5, 5};
  check_copy<level::input>(a, {2, 3, 2, 5}, [](auto &&r, auto to) {
    return ranges::unique_copy(r, static_cast<decltype(to) &&>(to));
  });
  // Each element is compared with the last one that was copied.
  check_copy<level::input>(a, {2, 5}, [](auto &&r, auto to) {
    return ranges::unique_copy(r, static_cast<decltype(to) &&>(to), {}, half);
  });
  check_copy<level::input>(a, {2, 3, 2, 5}, [](auto &&r, auto to) {
    return ranges::unique_copy(r, static_cast<decltype(to) &&>(to),
                               [](int x, int y) { return x % 2 == y % 2; });
  });
  int b[1] = {};
  CHECK(ranges::unique_copy(a, a, b).out == b && b[0] == 0);
  CHECK(ranges::unique_copy(a + 6, a + 7, b).out == b + 1 && b[0] == 5);
  static_assert(
      hs::is_same_v<decltype(ranges::unique_copy(gone{}, a)),
                    ranges::unique_copy_result<ranges::dangling, int *>>);
}

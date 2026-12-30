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
using kinds::holds;
using kinds::item;
using kinds::place;
using kinds::sink;
using kinds::stop;

namespace {
constexpr bool is_even(int x) { return x % 2 == 0; }
constexpr int half(int x) { return x / 2; }

/// Gives numbers of 32 bits that look random.
struct source {
  unsigned state = 2463534242U;
  static constexpr unsigned min() { return 0; }
  static constexpr unsigned max() { return 0xffffffffU; }
  constexpr unsigned operator()() {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
  }
};

/// An iterator that has its own way to exchange two elements.
struct trading {
  using value_type = int;
  using difference_type = hs::ptrdiff_t;
  int *at = nullptr;
  constexpr int &operator*() const { return *at; }
  constexpr trading &operator++() {
    ++at;
    return *this;
  }
  constexpr trading operator++(int) { return {at++}; }
  friend constexpr bool operator==(trading, trading) = default;
  friend constexpr void iter_swap(const trading &a, const trading &b) {
    const int old = *a.at;
    *a.at = *b.at + 100;
    *b.at = old + 100;
  }
};
} // namespace

CONSTEXPR_TEST(ranges_change, same_value_for_all) {
  int a[4] = {};
  each_range<level::forward>(a, [&](auto &&r) {
    a[2] = 1;
    CHECK(place(ranges::fill(r, 7)) == a + 4 && holds(a, {7, 7, 7, 7}));
  });
  CHECK(place(ranges::fill(sink<int>(a), stop<int>{a + 2}, short{8})) == a + 2);
  CHECK(holds(a, {8, 8, 7, 7}));
  // The value may be one of the elements.
  CHECK(ranges::fill(a + 1, a + 4, a[2]) == a + 4 && holds(a, {8, 7, 7, 7}));
  CHECK(ranges::fill(a, a, 1) == a && a[0] == 8);
  char text[3] = {'a', 'b', 'c'};
  ranges::fill(text, 'x');
  CHECK(holds(text, {'x', 'x', 'x'}));
  item items[2] = {};
  ranges::fill(items, {4, 'd'}); // Braces are enough for an element.
  CHECK(items[1].name == 'd');
  static_assert(
      hs::is_same_v<decltype(ranges::fill(gone{}, 1)), ranges::dangling>);
}
CONSTEXPR_TEST(ranges_change, same_value_for_some) {
  int a[4] = {};
  CHECK(place(ranges::fill_n(sink<int>(a), 3, 7)) == a + 3);
  CHECK(holds(a, {7, 7, 7, 0}));
  CHECK(ranges::fill_n(a, 2, 8L) == a + 2 && holds(a, {8, 8, 7, 0}));
  CHECK(ranges::fill_n(a, 0, 1) == a && ranges::fill_n(a, -1, 1) == a);
  kinds::each<level::forward>([&](auto make) {
    CHECK(place(ranges::fill_n(make(a + 1), 2, 9)) == a + 3);
  });
  CHECK(holds(a, {8, 9, 9, 0}));
}
CONSTEXPR_TEST(ranges_change, results_of_a_function) {
  int a[4] = {};
  int last = 0;
  const auto next = [&last] { return ++last; };
  each_range<level::forward>(a, [&](auto &&r) {
    last = 0;
    CHECK(place(ranges::generate(r, next)) == a + 4);
    CHECK(holds(a, {1, 2, 3, 4}));
  });
  CHECK(place(ranges::generate(sink<int>(a), stop<int>{a + 2}, next)) == a + 2);
  CHECK(place(ranges::generate_n(sink<int>(a), 1, next)) == a + 1);
  CHECK(holds(a, {7, 6, 3, 4}));
  CHECK(ranges::generate_n(a, 0, next) == a);
  CHECK(ranges::generate_n(a, -1, next) == a && last == 7);
  static_assert(hs::is_same_v<decltype(ranges::generate(gone{}, next)),
                              ranges::dangling>);
}
CONSTEXPR_TEST(ranges_change, new_values_for_old_ones) {
  int a[5] = {};
  const int before[5] = {3, 2, 4, 1, 2};
  each_range<level::input>(a, [&](auto &&r) {
    ranges::copy(before, a);
    CHECK(place(ranges::replace(r, 2, 9)) == a + 5);
    CHECK(holds(a, {3, 9, 4, 1, 9}));
  });
  each_range<level::input>(a, [&](auto &&r) {
    ranges::copy(before, a);
    CHECK(place(ranges::replace_if(r, is_even, 9)) == a + 5);
    CHECK(holds(a, {3, 9, 9, 1, 9}));
  });
  ranges::copy(before, a);
  // The value may be of another type, and so may the one that is looked for.
  CHECK(ranges::replace(a, 1L, short{7}, half) == a + 5);
  CHECK(holds(a, {7, 7, 4, 1, 7}));
  CHECK(ranges::replace_if(a, a + 3, is_even, 8, half) == a + 3);
  CHECK(holds(a, {7, 7, 8, 1, 7}));
  item items[] = {{3, 'c'}, {1, 'a'}};
  ranges::replace(items, 'a', {4, 'd'}, &item::name);
  ranges::replace_if(
      items, [](int key) { return key == 3; }, {5, 'e'}, &item::key);
  CHECK(items[0].name == 'e' && items[1].key == 4);
  static_assert(
      hs::is_same_v<decltype(ranges::replace(gone{}, 1, 2)), ranges::dangling>);
  static_assert(hs::is_same_v<decltype(ranges::replace_if(gone{}, is_even, 2)),
                              ranges::dangling>);
}
CONSTEXPR_TEST(ranges_change, what_a_function_makes_of_them) {
  int a[] = {3, 1, 4};
  each_range<level::input>(a, [&](auto &&r) {
    int b[4] = {};
    const auto [in, out] =
        ranges::transform(r, sink<int>(b), [](int x) { return x * x; });
    CHECK(place(in) == a + 3 && place(out) == b + 3);
    CHECK(holds(b, {9, 1, 16, 0}));
  });
  const item items[] = {{3, 'c'}, {1, 'a'}};
  char names[2] = {};
  CHECK(ranges::transform(items, names, &item::name).out == names + 2);
  CHECK(holds(names, {'c', 'a'}));
  int keys[2] = {};
  CHECK(ranges::transform(items, items + 2, keys, hs::negate<>(), &item::key)
            .in == items + 2);
  CHECK(holds(keys, {-3, -1}));
  // In its own place.
  CHECK(ranges::transform(a, a, half).out == a + 3 && holds(a, {1, 0, 2}));
  static_assert(
      hs::is_same_v<decltype(ranges::transform(gone{}, a, half)),
                    ranges::unary_transform_result<ranges::dangling, int *>>);
}
CONSTEXPR_TEST(ranges_change, what_a_function_makes_of_two) {
  int a[] = {3, 1, 4};
  int b[] = {10, 20};
  each_two<level::input, level::input>(a, b, [&](auto &&r, auto &&other) {
    int c[3] = {};
    const auto [in1, in2, out] =
        ranges::transform(r, other, sink<int>(c), hs::plus<>());
    CHECK(place(in1) == a + 2 && place(in2) == b + 2 && place(out) == c + 2);
    CHECK(holds(c, {13, 21, 0}));
  });
  int c[3] = {};
  // Each range has its own projection, and the shorter one ends the work.
  CHECK(ranges::transform(b, a, c, hs::minus<>(), half, hs::negate<>()).in2 ==
        a + 2);
  CHECK(holds(c, {8, 11, 0}));
  CHECK(ranges::transform(a, a, b, b + 2, c, hs::plus<>()).out == c);
  static_assert(
      hs::is_same_v<
          decltype(ranges::transform(gone{}, b, c, hs::plus<>())),
          ranges::binary_transform_result<ranges::dangling, int *, int *>>);
}
CONSTEXPR_TEST(ranges_change, elements_of_two_ranges) {
  int a[] = {1, 2, 3};
  int b[] = {8, 9};
  int turns = 0;
  each_two<level::input, level::input>(a, b, [&](auto &&r, auto &&other) {
    const auto [in1, in2] = ranges::swap_ranges(r, other);
    CHECK(place(in1) == a + 2 && place(in2) == b + 2);
    CHECK(++turns % 2 == 0 ? a[0] == 1 && b[1] == 9 : a[1] == 9 && b[0] == 1);
    CHECK_EQ(a[2], 3);
  });
  int c[] = {1, 2, 3};
  int d[] = {8, 9};
  CHECK(ranges::swap_ranges(d, c).in2 == c + 2 && holds(c, {8, 9, 3}));
  CHECK(ranges::swap_ranges(d, d, c, c + 3).in1 == d && c[0] == 8);
  // The iterator may have its own way.
  ranges::swap_ranges(trading{c}, trading{c + 1}, trading{d}, trading{d + 1});
  CHECK(c[0] == 101 && d[0] == 108);
  static_assert(
      hs::is_same_v<decltype(ranges::swap_ranges(gone{}, a)),
                    ranges::swap_ranges_result<ranges::dangling, int *>>);
}
CONSTEXPR_TEST(ranges_change, elements_chosen_at_random) {
  int a[] = {1, 2, 3, 4, 5, 6};
  source random;
  each_range<level::input>(a, [&](auto &&r) {
    int b[4] = {};
    CHECK(ranges::sample(r, b, 3, random) == b + 3);
    CHECK(b[3] == 0);
    for (int i = 0; i < 3; ++i) {
      CHECK(ranges::count(a, b[i]) == 1 && ranges::count(b, b[i]) == 1);
    }
  });
  int b[8] = {};
  // A range that can be read twice keeps its order.
  each_range<level::forward>(a, [&](auto &&r) {
    CHECK(place(ranges::sample(r, sink<int>(b), 4, random)) == b + 4);
    CHECK(ranges::is_sorted(b, b + 4) && b[0] > 0 && b[4] == 0);
  });
  // All of them if there aren't so many.
  CHECK(ranges::sample(a, a + 6, b, 8, random) == b + 6);
  CHECK(ranges::equal(b, b + 6, a, a + 6));
  CHECK(ranges::sample(a, b, 0, random) == b);
  CHECK(ranges::sample(a, b, -1, source()) == b);
  static_assert(hs::uniform_random_bit_generator<source>);
  static_assert(!hs::uniform_random_bit_generator<int (*)()>);
}

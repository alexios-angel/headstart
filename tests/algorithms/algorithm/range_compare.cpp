// needs: c++20
#include "algorithms/range_kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/functional.hpp>
#include <headstart/ranges.hpp>

#include <iterator>
#if _GLIBCXX_RELEASE >= 14 && !(defined(__clang__) && __clang_major__ < 17)
#include <ranges>
#define HEADSTART_ASKS_STD 1
#endif

namespace hs = headstart;
namespace ranges = headstart::ranges;
using hs::detail::level;
using kinds::each_range;
using kinds::each_two;
using kinds::gone;
using kinds::item;
using kinds::place;

namespace {
constexpr bool is_same_way(int a, int b) { return a % 2 == b % 2; }

/// An iterator that can count to no more than 127.
struct near_sighted {
  using value_type = int;
  using difference_type = signed char;

  const int *at = nullptr;

  constexpr const int &operator*() const { return *at; }
  constexpr near_sighted &operator++() {
    ++at;
    return *this;
  }
  constexpr near_sighted operator++(int) {
    const near_sighted old = *this;
    ++at;
    return old;
  }
  friend constexpr bool operator==(const near_sighted &,
                                   const near_sighted &) = default;
};

/// A range that knows its size, but whose end doesn't tell it.
template <class It> struct counted {
  It first;
  kinds::stop<int> last;
  unsigned count;
  constexpr It begin() { return static_cast<It &&>(first); }
  constexpr kinds::stop<int> end() const { return last; }
  [[nodiscard]] constexpr unsigned size() const { return count; }
};
template <hs::size_t N> constexpr counted<int *> count_of(int (&a)[N]) {
  return {a, {a + N}, static_cast<unsigned>(N)};
}
template <hs::size_t N>
constexpr counted<kinds::once<int>> count_once(int (&a)[N]) {
  return {kinds::once<int>(a), {a + N}, static_cast<unsigned>(N)};
}
/// Counts how often it is asked.
struct asked {
  int *times;
  constexpr bool operator()(int a, int b) const {
    ++*times;
    return a == b;
  }
};
} // namespace

CONSTEXPR_TEST(ranges_compare, first_difference) {
  int a[] = {3, 1, 4, 1};
  int b[] = {3, 1, 5};
  each_two<level::input, level::input>(a, b, [&](auto &&r, auto &&other) {
    const auto [x, y] = ranges::mismatch(r, other);
    CHECK(place(x) == a + 2 && place(y) == b + 2);
  });
  each_two<level::input, level::input>(a, b, [&](auto &&r, auto &&other) {
    const auto [x, y] = ranges::mismatch(r, other, is_same_way);
    CHECK(place(x) == a + 2 && place(y) == b + 2);
  });
  CHECK(ranges::mismatch(a, a + 2, b, b + 3).in1 == a + 2);
  CHECK(ranges::mismatch(a, b, {}, {}, [](int x) {
          return x == 5 ? 4 : x;
        }).in2 == b + 3);
  item items[] = {{3, 'c'}, {2, 'a'}};
  CHECK(ranges::mismatch(items, b, {}, &item::key).in1 == items + 1);
  using half = decltype(ranges::mismatch(gone{}, a));
  static_assert(
      hs::is_same_v<half, ranges::mismatch_result<ranges::dangling, int *>>);
  using other_half = decltype(ranges::mismatch(a, gone{}));
  static_assert(
      hs::is_same_v<other_half,
                    ranges::mismatch_result<int *, ranges::dangling>>);
}
CONSTEXPR_TEST(ranges_compare, same_elements) {
  int a[] = {3, 1, 4};
  int same[] = {3, 1, 4};
  int longer[] = {3, 1, 4, 1};
  each_two<level::input, level::input>(
      a, same, [](auto &&r, auto &&other) { CHECK(ranges::equal(r, other)); });
  each_two<level::input, level::input>(a, longer, [](auto &&r, auto &&other) {
    CHECK(!ranges::equal(r, other));
  });
  each_two<level::input, level::input>(longer, a, [](auto &&r, auto &&other) {
    CHECK(!ranges::equal(r, other, is_same_way));
  });
  int less[] = {-3, -1, -4};
  CHECK(ranges::equal(a, less, {}, hs::negate<>()));
  CHECK(!ranges::equal(a, less, {}, hs::negate<>(), hs::negate<>()));
  CHECK(ranges::equal(a, a, a, a) && !ranges::equal(a, a, a, a + 1));
}
CONSTEXPR_TEST(ranges_compare, lengths_come_first) {
  int a[] = {3, 1, 4};
  int longer[] = {3, 1, 4, 1};
  int times = 0;
  CHECK(!ranges::equal(a, longer, asked{&times}));
  CHECK(!ranges::equal(count_of(a), count_once(longer), asked{&times}));
  CHECK(!ranges::is_permutation(a, longer, asked{&times}));
  CHECK(!ranges::is_permutation(count_of(a), count_of(longer), asked{&times}));
  CHECK_EQ(times, 0);
  CHECK(ranges::equal(count_once(a), count_of(a), asked{&times}));
  CHECK_EQ(times, 3);
}
CONSTEXPR_TEST(ranges_compare, both_ends) {
  int a[] = {3, 1, 4, 1};
  int front[] = {3, 1};
  int back[] = {4, 1};
  each_two<level::input, level::input>(a, front, [](auto &&r, auto &&word) {
    CHECK(ranges::starts_with(r, word));
  });
  each_two<level::input, level::input>(a, back, [](auto &&r, auto &&word) {
    CHECK(!ranges::starts_with(r, word));
  });
  each_two<level::forward, level::forward>(a, back, [](auto &&r, auto &&word) {
    CHECK(ranges::ends_with(r, word));
  });
  each_two<level::forward, level::forward>(a, front, [](auto &&r, auto &&word) {
    CHECK(!ranges::ends_with(r, word));
  });
  CHECK(!ranges::starts_with(front, a) && !ranges::ends_with(back, a));
  CHECK(ranges::starts_with(a, a, a, a) && ranges::ends_with(a, a, a, a));
  CHECK(ranges::starts_with(a, a) && ranges::ends_with(a, a));
  CHECK(ranges::ends_with(a, a + 2, front, front + 2));
  CHECK(!ranges::ends_with(a, a + 1, front, front + 2));
  CHECK(ranges::ends_with(count_once(a), count_once(back)));
  CHECK(!ranges::ends_with(count_once(back), count_once(a)));
  int long_row[200] = {};
  const near_sighted it{a};
  CHECK(!ranges::ends_with(it, ranges::next(it, 1), long_row, long_row + 200));
  int less[] = {-4, -1};
  CHECK(ranges::ends_with(a, less, {}, hs::negate<>()));
  CHECK(!ranges::starts_with(a, less, {}, {}, hs::negate<>()));
}
CONSTEXPR_TEST(ranges_compare, row_longer_than_a_distance) {
  using number = unsigned long long;
  for (const number count : {number{1} << 63U, (number{1} << 63U) + 1,
                             (number{1} << 63U) + 5, ~number{0}}) {
    const auto row = hs::views::iota(number{0}, count);
    const number front[] = {0, 1, 2};
    const number back[] = {count - 3, count - 2, count - 1};
    CHECK(hs::mismatch(row.begin(), row.end(), front, front + 3).second ==
          front + 3);
    CHECK(hs::mismatch(front, front + 3, row.begin(), row.end()).first ==
          front + 3);
    CHECK(ranges::mismatch(row, front).in2 == front + 3);
    CHECK(ranges::starts_with(row, front) && !ranges::starts_with(front, row));
    CHECK(ranges::ends_with(row, back) && !ranges::ends_with(back, row));
    CHECK(ranges::ends_with(row.begin(), row.end(), back, back + 3));
    CHECK(!ranges::ends_with(back, back + 3, row.begin(), row.end()));
  }
}
#if HEADSTART_ASKS_STD
/// The distance between two of these is a class.
CONSTEXPR_TEST(ranges_compare, long_row_of_std) {
  const auto row = std::views::iota(0ULL, ~0ULL);
  const unsigned long long front[] = {0, 1, 2};
  CHECK(ranges::starts_with(row, front) && !ranges::starts_with(front, row));
  CHECK(!ranges::ends_with(front, row));
}
#endif
CONSTEXPR_TEST(ranges_compare, any_order) {
  int a[] = {3, 1, 4, 1, 5};
  int shuffled[] = {3, 5, 1, 4, 1};
  int other[] = {3, 5, 5, 4, 1};
  each_two<level::forward, level::forward>(
      a, shuffled,
      [](auto &&r, auto &&more) { CHECK(ranges::is_permutation(r, more)); });
  each_two<level::forward, level::forward>(a, other, [](auto &&r, auto &&more) {
    CHECK(!ranges::is_permutation(r, more));
  });
  CHECK(!ranges::is_permutation(a, a + 5, shuffled, shuffled + 4));
  CHECK(ranges::is_permutation(a, a, a, a));
  item items[] = {{5, 'c'}, {1, 'a'}, {4, 'd'}, {3, 'e'}, {1, 'b'}};
  CHECK(ranges::is_permutation(items, a, {}, &item::key));
  CHECK(ranges::is_permutation(a, items, {}, {}, &item::key));
  int less[] = {-1, -1, -3, -4, -5};
  CHECK(ranges::is_permutation(a, less, {}, hs::negate<>()));
}
CONSTEXPR_TEST(ranges_compare, order_of_words) {
  int a[] = {3, 1, 4};
  int greater[] = {3, 2};
  int longer[] = {3, 1, 4, 1};
  each_two<level::input, level::input>(a, greater, [](auto &&r, auto &&other) {
    CHECK(ranges::lexicographical_compare(r, other));
  });
  each_two<level::input, level::input>(greater, a, [](auto &&r, auto &&other) {
    CHECK(!ranges::lexicographical_compare(r, other));
  });
  each_two<level::input, level::input>(a, longer, [](auto &&r, auto &&other) {
    CHECK(ranges::lexicographical_compare(r, other));
  });
  CHECK(!ranges::lexicographical_compare(a, a));
  CHECK(ranges::lexicographical_compare(greater, a, ranges::greater()));
  // Each of them has its own projection, whichever comes first.
  int less[] = {-3, -2};
  const auto negate = hs::negate<>();
  CHECK(ranges::lexicographical_compare(a, less, {}, {}, negate));
  CHECK(!ranges::lexicographical_compare(less, a, {}, negate));
  CHECK(!ranges::lexicographical_compare(a, a + 1, a, a));
  CHECK(ranges::lexicographical_compare(a, a, a, a + 1));
}
CONSTEXPR_TEST(ranges_compare, one_set_in_another) {
  int all[] = {1, 1, 2, 4, 5};
  int some[] = {1, 1, 4};
  int others[] = {1, 3};
  each_two<level::input, level::input>(all, some, [](auto &&r, auto &&part) {
    CHECK(ranges::includes(r, part));
  });
  each_two<level::input, level::input>(all, others, [](auto &&r, auto &&part) {
    CHECK(!ranges::includes(r, part));
  });
  CHECK(!ranges::includes(some, all));
  CHECK(ranges::includes(all, all + 1, some, some));
  CHECK(!ranges::includes(all, all, some, some + 1));
  int less[] = {-1, -4};
  CHECK(ranges::includes(all, less, {}, {}, hs::negate<>()));
  CHECK(!ranges::includes(less, some, {}, hs::negate<>()));
}
CONSTEXPR_TEST(ranges_compare, in_order) {
  int a[] = {1, 1, 3, 2, 5};
  each_range<level::forward>(a, [&](auto &&r) {
    CHECK(place(ranges::is_sorted_until(r)) == a + 3);
    CHECK(!ranges::is_sorted(r));
  });
  each_range<level::forward>(a, [&](auto &&r) {
    CHECK(place(ranges::is_sorted_until(r, ranges::greater())) == a + 2);
  });
  CHECK(ranges::is_sorted(a, a + 3) && ranges::is_sorted(a, a));
  CHECK(ranges::is_sorted_until(a, a + 3) == a + 3);
  CHECK(!ranges::is_sorted(a, a + 3, {}, hs::negate<>()));
  static_assert(hs::is_same_v<decltype(ranges::is_sorted_until(gone{})),
                              ranges::dangling>);
}
CONSTEXPR_TEST(ranges_compare, heaps) {
  int a[] = {5, 4, 3, 1, 9};
  each_range<level::random_access>(a, [&](auto &&r) {
    CHECK(place(ranges::is_heap_until(r)) == a + 4);
    CHECK(!ranges::is_heap(r));
  });
  CHECK(ranges::is_heap(a, a + 4) && ranges::is_heap(a, a));
  CHECK(ranges::is_heap_until(a, ranges::greater()) == a + 1);
  CHECK(!ranges::is_heap(a, a + 4, {}, hs::negate<>()));
  static_assert(
      hs::is_same_v<decltype(ranges::is_heap_until(gone{})), ranges::dangling>);
}

// needs: c++20
#include "algorithms/range_kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/functional.hpp>

namespace hs = headstart;
namespace ranges = headstart::ranges;
using hs::detail::level;
using kinds::careful;
using kinds::each_range;
using kinds::each_two;
using kinds::gone;
using kinds::item;
using kinds::place;
using kinds::stop;
using kinds::twins;

namespace {
/// Whether an algorithm gave the part between two places.
template <class It, class T>
constexpr bool is_part(const ranges::subrange<It> &part, T *first, T *last) {
  return place(part.begin()) == first && place(part.end()) == last;
}
constexpr bool is_odd(int x) { return x % 2 != 0; }
} // namespace

CONSTEXPR_TEST(ranges_parts, last_element) {
  const int a[] = {2, 3, 2, 5, 4};
  each_range<level::forward>(a, [&](auto &&r) {
    const auto *const end = a + 5;
    CHECK(is_part(ranges::find_last(r, 2), a + 2, end));
    CHECK(is_part(ranges::find_last(r, 7), end, end));
    CHECK(is_part(ranges::find_last_if(r, is_odd), a + 3, end));
    CHECK(is_part(ranges::find_last_if_not(r, is_odd), a + 4, end));
    CHECK(is_part(ranges::find_last_if_not(r, [](int) { return true; }), end,
                  end));
    CHECK(is_part(ranges::find_last(r.begin(), r.end(), 4), a + 4, end));
  });
  CHECK(ranges::find_last(a, a, 2).empty());
  const item items[] = {{1, 'a'}, {2, 'b'}, {1, 'c'}, {3, 'd'}};
  CHECK(ranges::find_last(items, 1, &item::key).begin()->name == 'c');
  CHECK(ranges::find_last_if(items, is_odd, &item::negative).size() == 1);
  CHECK(ranges::find_last_if_not(items, is_odd, &item::key).size() == 3);
  static_assert(
      hs::is_same_v<decltype(ranges::find_last(gone{}, 1)), ranges::dangling>);
}
CONSTEXPR_TEST(ranges_parts, another_range) {
  const int a[] = {1, 2, 1, 2, 1, 3};
  const int b[] = {1, 2, 1};
  each_two<level::forward, level::forward>(a, b, [&](auto &&r, auto &&word) {
    CHECK(is_part(ranges::search(r, word), a + 0, a + 3));
    CHECK(is_part(ranges::find_end(r, word), a + 2, a + 5));
    const auto first = ranges::begin(r);
    const auto from = ranges::begin(word);
    const auto r_end = ranges::end(r);
    const auto word_end = ranges::end(word);
    CHECK(is_part(ranges::search(first, r_end, from, word_end), a + 0, a + 3));
    // Nothing is found at once, but never as the last one.
    CHECK(is_part(ranges::search(first, r_end, from, from), a + 0, a + 0));
    CHECK(is_part(ranges::find_end(first, r_end, from, from), a + 6, a + 6));
    // The word is longer than what there is.
    CHECK(is_part(ranges::search(from, word_end, first, r_end), b + 3, b + 3));
    CHECK(
        is_part(ranges::find_end(from, word_end, first, r_end), b + 3, b + 3));
  });
  const int c[] = {1, 3, 1};
  each_two<level::forward, level::forward>(a, c, [&](auto &&r, auto &&word) {
    CHECK(is_part(ranges::search(r, word), a + 6, a + 6));
    CHECK(is_part(ranges::find_end(r, word), a + 6, a + 6));
  });
  static_assert(
      hs::is_same_v<decltype(ranges::search(gone{}, a)), ranges::dangling>);
  static_assert(hs::is_same_v<decltype(ranges::search(a, gone{})),
                              ranges::subrange<const int *>>);
  static_assert(hs::is_same_v<decltype(ranges::find_end(gone{}, gone{})),
                              ranges::dangling>);
}
CONSTEXPR_TEST(ranges_parts, another_range_with_projections) {
  const item items[] = {{1, 'a'}, {2, 'b'}, {1, 'c'}, {2, 'd'}};
  const careful word[] = {-1, -2};
  const auto &as_number = &careful::value;
  const auto found =
      ranges::search(items, word, {}, &item::negative, as_number);
  CHECK(found.begin() == items && found.size() == 2);
  const auto last =
      ranges::find_end(items, word, {}, &item::negative, as_number);
  CHECK(last.begin() == items + 2 && last.end() == items + 4);
  // A function that isn't symmetric gets the element first.
  const int a[] = {1, 5, 2, 7, 3};
  const int limits[] = {4, 1};
  CHECK(ranges::search(a, limits, ranges::greater()).begin() == a + 1);
  CHECK(ranges::find_end(a, limits, ranges::greater()).begin() == a + 3);
}
CONSTEXPR_TEST(ranges_parts, several_in_a_row) {
  const int a[] = {7, 5, 5, 7, 5, 5, 5, 7};
  each_range<level::forward>(a, [&](auto &&r) {
    CHECK(is_part(ranges::search_n(r, 2, 5), a + 1, a + 3));
    CHECK(is_part(ranges::search_n(r, 3, 5), a + 4, a + 7));
    CHECK(is_part(ranges::search_n(r, 4, 5), a + 8, a + 8));
    CHECK(is_part(ranges::search_n(r, 9, 5), a + 8, a + 8));
    CHECK(is_part(ranges::search_n(r, 0, 5), a + 0, a + 0));
    CHECK(is_part(ranges::search_n(r, -1, 5), a + 0, a + 0));
    CHECK(is_part(ranges::search_n(r.begin(), r.end(), 1, 5), a + 1, a + 2));
    CHECK(is_part(ranges::search_n(r, 2, 6, ranges::less()), a + 1, a + 3));
  });
  const item items[] = {{1, 'a'}, {2, 'b'}, {2, 'c'}};
  const auto twos = ranges::search_n(items, 2, -2, {}, &item::negative);
  CHECK(twos.begin()->name == 'b' && twos.size() == 2);
  static_assert(hs::is_same_v<decltype(ranges::search_n(gone{}, 1, 1)),
                              ranges::dangling>);
}
CONSTEXPR_TEST(ranges_parts, equal_range) {
  const int a[] = {1, 3, 3, 3, 5, 8};
  each_range<level::forward>(a, [&](auto &&r) {
    for (int x = 0; x < 10; ++x) {
      const auto found = ranges::equal_range(r, x);
      CHECK(found.begin() == ranges::lower_bound(r, x));
      CHECK(found.end() == ranges::upper_bound(r, x));
    }
    CHECK(is_part(ranges::equal_range(r.begin(), r.end(), 3), a + 1, a + 4));
  });
  const item items[] = {{4, 'a'}, {2, 'b'}, {2, 'c'}, {1, 'd'}};
  const auto twos = ranges::equal_range(items, -2, {}, &item::negative);
  CHECK(twos.begin()->name == 'b' && twos.end()->name == 'd');
  CHECK(ranges::equal_range(items, 3, ranges::greater(), &item::key).begin() ==
        items + 1);
  static_assert(hs::is_same_v<decltype(ranges::equal_range(gone{}, 1)),
                              ranges::dangling>);
}
// Large enough for the ways that take many elements at once.
TEST(ranges_parts, many_elements) {
  int a[300] = {};
  ranges::generate(a, [n = 0]() mutable { return n++ % 100; });
  const int word[] = {97, 98, 99};
  CHECK(is_part(ranges::search(a, word), a + 97, a + 100));
  CHECK(is_part(ranges::find_end(a, word), a + 297, a + 300));
  const int other[] = {97, 99};
  CHECK(is_part(ranges::search(a, other), a + 300, a + 300));
}

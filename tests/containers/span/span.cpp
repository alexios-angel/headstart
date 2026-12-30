#include "check.hpp"

#include <headstart/array.hpp>
#include <headstart/span.hpp>
#include <headstart/type_traits.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;

constexpr int sum(hs::span<const int> numbers) {
  int all = 0;
  for (const int number : numbers) {
    all += number;
  }
  return all;
}

CONSTEXPR_TEST(span, looks_at_every_kind_of_row) {
  int row[] = {1, 2, 3};
  const int fixed[] = {4, 5};
  hs::array<int, 2> numbers = {6, 7};
  const hs::array<int, 2> others = {8, 9};
  CHECK_EQ(sum(row), 6);
  CHECK_EQ(sum(fixed), 9);
  CHECK_EQ(sum(numbers), 13);
  CHECK_EQ(sum(others), 17);
  CHECK_EQ(sum({row, 2}), 3);
  CHECK_EQ(sum({row + 1, row + 3}), 5);
  CHECK_EQ(sum({}), 0);
  hs::span<int> view = row;
  view[1] = 20;
  CHECK(row[1] == 20 && view.size() == 3 &&
        view.size_bytes() == 3 * sizeof(int));
  CHECK_EQ(sum(view), 24);
  const hs::span<int, 3> all = row;
  CHECK_EQ(sum(all), 24);
}
CONSTEXPR_20_TEST(span, looks_at_a_vector) {
  hs::vector<int> row = {1, 2, 3};
  CHECK_EQ(sum(row), 6);
  CHECK_EQ(sum(hs::vector<int>{4, 5}), 9);
  const hs::span view(row);
  static_assert(hs::is_same_v<decltype(view), const hs::span<int>>);
  view.front() = 7;
  CHECK_EQ(row[0], 7);
}

CONSTEXPR_TEST(span, finds_out_its_type) {
  int row[3] = {};
  hs::array<int, 2> numbers = {};
  const hs::array<int, 2> others = {};
  static_assert(hs::is_same_v<decltype(hs::span(row)), hs::span<int, 3>>);
  static_assert(hs::is_same_v<decltype(hs::span(numbers)), hs::span<int, 2>>);
  static_assert(
      hs::is_same_v<decltype(hs::span(others)), hs::span<const int, 2>>);
  static_assert(hs::is_same_v<decltype(hs::span(row, 2)), hs::span<int>>);
  static_assert(hs::is_same_v<decltype(hs::span(row, row + 2)), hs::span<int>>);
  static_assert(hs::is_same_v<hs::span<const int>::value_type, int>);
  static_assert(hs::is_same_v<hs::span<const int>::element_type, const int>);
  static_assert(sizeof(hs::span<int, 3>) == sizeof(int *));
  static_assert(sizeof(hs::span<int>) == 2 * sizeof(int *));
  static_assert(hs::is_trivially_copyable_v<hs::span<int>>);
  CHECK(hs::span(row).data() == row);
}

struct base {};
struct derived : base {};
CONSTEXPR_TEST(span, refuses_what_it_can_not_look_at) {
  using hs::is_constructible_v;
  using hs::is_convertible_v;
  static_assert(!is_constructible_v<hs::span<int>, const int (&)[2]>);
  static_assert(!is_constructible_v<hs::span<int>, hs::span<const int>>);
  static_assert(is_convertible_v<hs::span<int>, hs::span<const int>>);
  static_assert(!is_constructible_v<hs::span<base>, hs::span<derived>>);
  static_assert(!is_constructible_v<hs::span<long>, int (&)[2]>);
  static_assert(!is_constructible_v<hs::span<int>, hs::vector<int>>,
                "the vector would be gone");
  static_assert(is_constructible_v<hs::span<const int>, hs::vector<int>>);
  static_assert(!is_constructible_v<hs::span<int, 3>, int (&)[2]>);
  static_assert(!is_constructible_v<hs::span<int, 3>, hs::span<int, 2>>);
  static_assert(!is_constructible_v<hs::span<int, 3>, hs::array<int, 2> &>);
  static_assert(!hs::is_default_constructible_v<hs::span<int, 3>>);
  static_assert(hs::is_default_constructible_v<hs::span<int, 0>>);
  // A length that only the program knows may be wrong, so it takes a word more.
  static_assert(is_constructible_v<hs::span<int, 3>, hs::span<int>>);
  static_assert(!is_convertible_v<hs::span<int>, hs::span<int, 3>>);
  static_assert(is_convertible_v<hs::span<int, 3>, hs::span<int>>);
  static_assert(!is_convertible_v<hs::vector<int> &, hs::span<int, 3>>);
  static_assert(is_convertible_v<hs::vector<int> &, hs::span<int>>);
}

CONSTEXPR_TEST(span, gives_a_part) {
  int row[] = {0, 1, 2, 3, 4, 5};
  const hs::span<int, 6> all = row;
  const hs::span<int> view = row;
  CHECK(all.first<2>().back() == 1 && all.last<2>().front() == 4);
  CHECK(all.subspan<1, 3>().size() == 3 && all.subspan<4>().front() == 4);
  static_assert(hs::is_same_v<decltype(all.first<2>()), hs::span<int, 2>>);
  static_assert(hs::is_same_v<decltype(all.subspan<4>()), hs::span<int, 2>>);
  static_assert(hs::is_same_v<decltype(view.subspan<4>()), hs::span<int>>);
  static_assert(
      hs::is_same_v<decltype(view.subspan<1, 3>()), hs::span<int, 3>>);
  CHECK(view.first(2).back() == 1 && view.last(2).front() == 4);
  CHECK(view.subspan(1, 3).back() == 3 && view.subspan(4).back() == 5);
  CHECK(view.subspan(6).empty() && view.first(0).empty() &&
        view.last(0).empty());
  CHECK(view.subspan<4>().back() == 5 && view.last<1>()[0] == 5);
}

CONSTEXPR_TEST(span, walks_both_ways) {
  int row[] = {1, 2, 3};
  const hs::span<int> view = row;
  CHECK(view.end() - view.begin() == 3 && view.cend() - view.cbegin() == 3);
  CHECK(*view.rbegin() == 3 && *(view.rend() - 1) == 1);
  CHECK(*view.crbegin() == 3 && view.crend() - view.crbegin() == 3);
  CHECK(view.front() == 1 && view.back() == 3 && view.at(1) == 2);
}

// No constant can look at the bytes of another type.
TEST(span, shows_its_bytes) {
  unsigned short row[] = {0x1212, 0x3434};
  const auto bytes = hs::as_bytes(hs::span(row));
  static_assert(decltype(bytes)::extent == 4);
  CHECK(bytes[0] == hs::byte{0x12} && bytes[3] == hs::byte{0x34});
  hs::as_writable_bytes(hs::span<unsigned short>(row))[0] = hs::byte{0x56};
  hs::as_writable_bytes(hs::span<unsigned short>(row))[1] = hs::byte{0x56};
  CHECK_EQ(row[0], 0x5656);
}

#if HEADSTART_EXCEPTIONS
// A constant can catch an exception only in C++26.
TEST(span, throws_at_a_place_behind_the_end) {
  int row[] = {1, 2};
  bool thrown = false;
  try {
    static_cast<void>(hs::span<int>(row).at(2));
  } catch (const hs::out_of_range &) {
    thrown = true;
  }
  CHECK(thrown);
}
#endif

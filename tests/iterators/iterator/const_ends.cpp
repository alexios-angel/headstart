// ranges::cbegin, cend and the like.
// needs: c++20
#include "check.hpp"

#include <headstart/array.hpp>
#include <headstart/iterator.hpp>
#include <headstart/span.hpp>
#include <headstart/string_view.hpp>

namespace hs = headstart;
namespace hr = headstart::ranges;
using hs::same_as;

namespace {
/// Its iterators can't be had from a constant one, like those of a filter.
struct needs_change {
  int numbers[3] = {1, 2, 3};
  [[nodiscard]] constexpr int *begin() { return numbers; }
  [[nodiscard]] constexpr int *end() { return numbers + 3; }
};
/// It ends where something else says so.
struct until_zero {
  struct last {
    friend constexpr bool operator==(const int *it, last) { return *it == 0; }
  };
  int numbers[3] = {1, 2, 0};
  [[nodiscard]] constexpr int *begin() { return numbers; }
  [[nodiscard]] constexpr const int *begin() const { return numbers; }
  [[nodiscard]] constexpr last end() const { return {}; }
};

template <class T>
concept has_cbegin = requires(T &&t) { hr::cbegin(static_cast<T &&>(t)); };
template <class T>
concept has_cend = requires(T &&t) { hr::cend(static_cast<T &&>(t)); };
template <class T>
concept has_crbegin = requires(T &&t) { hr::crbegin(static_cast<T &&>(t)); };
template <class T>
concept has_cdata = requires(T &&t) { hr::cdata(static_cast<T &&>(t)); };
} // namespace

CONSTEXPR_TEST(iterator, cbegin_reads_the_elements_of_a_container) {
  hs::array<int, 3> numbers = {1, 2, 3};
  static_assert(same_as<decltype(hr::cbegin(numbers)), const int *>);
  static_assert(same_as<decltype(hr::cend(numbers)), const int *>);
  CHECK_EQ(*hr::cbegin(numbers), 1);
  CHECK_EQ(hr::cend(numbers) - hr::cbegin(numbers), 3);
  CHECK_EQ(*hr::crbegin(numbers), 3);
  CHECK_EQ(hr::crend(numbers) - hr::crbegin(numbers), 3);
  static_assert(same_as<decltype(hr::cdata(numbers)), const int *>);
  CHECK(hr::cdata(numbers) == numbers.data());
  static_assert(noexcept(hr::cbegin(numbers)) && noexcept(hr::cend(numbers)));
  static_assert(noexcept(hr::cdata(numbers)));
}

CONSTEXPR_TEST(iterator, cbegin_reads_the_elements_of_someone_else) {
  int numbers[] = {1, 2, 3};
  const hs::span<int> all(numbers);
  using ends = hs::const_iterator<hr::iterator_t<hs::span<int>>>;
  static_assert(same_as<decltype(hr::cbegin(all)), ends>);
  static_assert(same_as<decltype(hr::cend(all)), ends>);
  static_assert(same_as<decltype(*hr::cbegin(all)), const int &>);
  static_assert(same_as<decltype(*hr::crbegin(all)), const int &>);
  static_assert(same_as<decltype(hr::cdata(all)), const int *>);
  CHECK_EQ(*hr::cbegin(all), 1);
  CHECK_EQ(hr::cend(all) - hr::cbegin(all), 3);
  CHECK_EQ(*hr::crbegin(all), 3);
  CHECK_EQ(hr::crend(all) - hr::crbegin(all), 3);
  CHECK(hr::cdata(all) == numbers);
  int sum = 0;
  for (auto it = hr::cbegin(all); it != hr::cend(all); ++it) {
    sum = sum * 10 + *it;
  }
  CHECK_EQ(sum, 123);
}

CONSTEXPR_TEST(iterator, cbegin_takes_what_is_never_constant) {
  needs_change range;
  static_assert(same_as<decltype(hr::cbegin(range)), //
                        hs::basic_const_iterator<int *>>);
  CHECK_EQ(*hr::cbegin(range), 1);
  CHECK(hr::cend(range) == range.numbers + 3);
  static_assert(same_as<decltype(hr::cdata(range)), const int *>);
  CHECK(hr::cdata(range) == range.numbers);
  static_assert(!has_cbegin<const needs_change &>);

  until_zero other;
  static_assert(same_as<decltype(hr::cbegin(other)), const int *>);
  static_assert(same_as<decltype(hr::cend(other)), until_zero::last>);
  CHECK(hr::cbegin(other) + 2 == hr::cend(other));
}

namespace {
static_assert(!has_cbegin<hs::array<int, 3>> && !has_cend<int[3]>);
static_assert(has_cbegin<hs::span<int>> && has_cend<hs::span<int>>);
static_assert(has_crbegin<hs::span<int>> && has_cdata<hs::span<int>>);
static_assert(has_cbegin<hs::string_view> && has_cdata<hs::string_view>);
static_assert(!has_crbegin<until_zero &> && !has_cbegin<int &>);

static_assert(hr::constant_range<const int[3]> && !hr::constant_range<int[3]>);
static_assert(hr::constant_range<hs::string_view>);
static_assert(hr::constant_range<const hs::array<int, 3>>);
static_assert(!hr::constant_range<const hs::span<int>>);
static_assert(hr::constant_range<hs::span<const int>>);
static_assert(!hr::constant_range<int>);

static_assert(same_as<hr::const_iterator_t<int[3]>, const int *>);
static_assert(same_as<hr::const_iterator_t<needs_change>,
                      hs::basic_const_iterator<int *>>);
static_assert(same_as<hr::const_sentinel_t<until_zero>, until_zero::last>);
static_assert(same_as<hr::range_const_reference_t<int[3]>, const int &>);
} // namespace

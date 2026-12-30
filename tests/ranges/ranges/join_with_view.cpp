// All elements of the ranges in a range, with a mark between two of them.
// needs: c++20
#include "../../algorithms/kinds.hpp"
#include "digits.hpp"
#include "like_std.hpp"

#include <headstart/array.hpp>
#include <headstart/ranges.hpp>
#include <headstart/string_view.hpp>
#include <headstart/utility.hpp>

namespace hs = headstart;
namespace hr = headstart::ranges;
namespace views = hs::views;
using hs::same_as;
using hs::detail::level;

namespace {
using row = hr::subrange<const int *>;
constexpr int numbers[] = {1, 2, 3, 4};
constexpr row part(int from, int to) {
  return row(numbers + from, numbers + to);
}
} // namespace

CONSTEXPR_TEST(ranges, join_with_puts_a_mark_between_rows) {
  const row rows[] = {part(0, 2), part(2, 2), part(2, 3), part(3, 4)};
  CHECK_EQ(digits(rows | views::join_with(9)), 1299394);
  CHECK_EQ(digits(views::join_with(rows, 9)), 1299394);
  // The mark is only there once, and still these are two places.
  const auto marks = rows | views::join_with(9);
  CHECK_EQ(marks.base().size(), 4U);
  CHECK(hr::next(marks.begin(), 2) != hr::next(marks.begin(), 3));
  CHECK_EQ(
      digits(rows | views::take(3) | views::join_with(hs::array<int, 2>{7, 8})),
      1278783);
  CHECK_EQ(digits(rows | views::join_with(views::empty<int>)), 1234);
  // There is no mark in front of the first one or behind the last one.
  CHECK_EQ(digits(rows | views::take(1) | views::join_with(9)), 12);
  CHECK_EQ(digits(rows | views::take(0) | views::join_with(9)), 0);
  const row none[] = {part(0, 0), part(0, 0), part(0, 0)};
  CHECK_EQ(digits(none | views::join_with(9)), 99);
  CHECK_EQ(digits(none | views::join_with(views::empty<int>)), 0);
}

CONSTEXPR_TEST(ranges, join_with_takes_rows_of_each_kind) {
  int own[] = {1, 2, 3};
  const int mark[] = {8, 9};
  kinds::each<level::input>([&](auto make) {
    auto one = [&](int from, int to) {
      return hr::subrange(make(own + from), make(own + to));
    };
    decltype(one(0, 0)) rows[] = {one(0, 0), one(0, 2), one(2, 3), one(3, 3)};
    CHECK_EQ(digits(rows | views::join_with(0)), 12030);
    CHECK_EQ(digits(views::join_with(rows, mark)), 891289389);
  });
}

CONSTEXPR_TEST(ranges, join_with_goes_through_each_kind) {
  row rows[] = {part(0, 0), part(0, 2), part(2, 3), part(3, 3)};
  kinds::each<level::input>([&](auto make) {
    const auto all = hr::subrange(make(rows), make(rows + 4));
    CHECK_EQ(digits(all | views::join_with(0)), 12030);
    CHECK_EQ(digits(hr::subrange(make(rows), make(rows)) | //
                    views::join_with(5)),
             0);
  });
}

CONSTEXPR_TEST(ranges, join_with_goes_back) {
  int own[] = {1, 2, 3};
  const int mark[] = {8, 9};
  kinds::each<level::bidirectional>([&](auto make) {
    auto one = [&](int from, int to) {
      return hr::subrange(make(own + from), make(own + to));
    };
    decltype(one(0, 0)) rows[] = {one(0, 0), one(0, 2), one(2, 3), one(3, 3)};
    auto all = views::join_with(hr::subrange(make(rows), make(rows + 4)), mark);
    CHECK_EQ(digits(all), 891289389);
    CHECK_EQ(digits(all | views::reverse), 983982198);
    auto it = all.end();
    CHECK_EQ(*--it, 9);
    CHECK(++it == all.end());
    // Without an element in the mark it goes over it.
    CHECK_EQ(
        digits(rows | views::join_with(views::empty<int>) | views::reverse),
        321);
  });
}

CONSTEXPR_TEST(ranges, join_with_keeps_a_row_that_nobody_else_does) {
  auto rows = views::iota(1, 4) |
              views::transform([](int n) { return hs::array<int, 2>{n, n}; });
  auto all = rows | views::join_with(0);
  CHECK_EQ(digits(all), 11022033);
  static_assert(!hr::forward_range<decltype(all)>);
  static_assert(!hr::range<const decltype(all)>);
}

CONSTEXPR_TEST(ranges, join_with_gives_the_elements_themselves) {
  int rows[2][2] = {{1, 2}, {3, 4}};
  int mark[] = {9};
  auto all = views::join_with(rows, mark);
  static_assert(same_as<decltype(*all.begin()), int &>);
  static_assert(same_as<decltype(hr::iter_move(all.begin())), int &&>);
  for (int &n : all) {
    ++n;
  }
  // The one mark is there for all rows.
  CHECK_EQ(rows[1][1], 5);
  CHECK_EQ(mark[0], 10);
  const auto first = all.begin();
  const auto between = hr::next(first, 2);
  const auto last = hr::next(first, 4);
  hr::iter_swap(first, last);
  CHECK(rows[0][0] == 5 && rows[1][1] == 2);
  hr::iter_swap(first, between);
  CHECK(rows[0][0] == 10 && mark[0] == 5);
  hr::iter_swap(between, last);
  CHECK(mark[0] == 2 && rows[1][1] == 5);
  hr::iter_swap(between, between);
  CHECK_EQ(mark[0], 2);
  static_assert(noexcept(hr::iter_swap(first, last)));

  // A mark is turned into an element, but the elements of a range stay as they
  // are. So this one has to copy.
  static_assert(same_as<decltype(*views::join_with(rows, 5L).begin()), int &>);
  static_assert(
      same_as<decltype(*views::join_with(rows, views::single(5L)).begin()),
              long>);
}

CONSTEXPR_TEST(ranges, join_with_can_be_constant) {
  using table = hs::array<hs::array<int, 2>, 2>;
  auto own = table{{{{1, 2}}, {{3, 4}}}} | views::join_with(0);
  hr::iterator_t<const decltype(own)> it = own.begin();
  CHECK(it == own.begin() && it == hs::as_const(own).begin());
  CHECK_EQ(digits(hs::as_const(own)), 12034);
  CHECK(hr::next(it, 5) == hs::as_const(own).end());
}

CONSTEXPR_TEST(ranges, join_with_makes_a_line_of_words) {
  const hs::string_view words[] = {"a", "", "bc"};
  char line[8] = {};
  char *end = line;
  for (char letter : words | views::join_with(' ')) {
    *end++ = letter;
  }
  CHECK(hs::string_view(line, end) == "a  bc");
  end = line;
  for (char letter : words | views::join_with(hs::string_view(", "))) {
    *end++ = letter;
  }
  CHECK(hs::string_view(line, end) == "a, , bc");
}

namespace {
template <class R, class Mark>
concept joins = requires(R &&range, Mark mark) {
  static_cast<R &&>(range) | views::join_with(mark);
};
static_assert(joins<int (&)[3][3], int>);
static_assert(joins<int (&)[3][3], long>);
static_assert(!joins<int (&)[3][3], int *>);
static_assert(!joins<int (&)[3], int>);

// Nobody gets back into a mark without knowing where that ends.
template <class Mark>
using marked = hr::join_with_view<hr::ref_view<row[2]>, Mark>;
static_assert(hr::bidirectional_range<marked<hr::subrange<const int *>>>);
static_assert(!hr::bidirectional_range<marked<hr::subrange<
                  hs::counted_iterator<const int *>, hs::default_sentinel_t>>>);

#if HEADSTART_ASKS_STD && __cpp_lib_ranges_join_with
template <class It, class Mark> consteval bool is_like_std() {
  using our_row = hr::subrange<It>;
  using their_row = std::ranges::subrange<It>;
  return like_std::are_alike<
             hr::join_with_view<hr::ref_view<our_row[2]>, hr::subrange<Mark>>,
             std::ranges::join_with_view<std::ranges::ref_view<their_row[2]>,
                                         std::ranges::subrange<Mark>>>() &&
         like_std::are_alike<
             hr::join_with_view<hr::ref_view<our_row[2]>,
                                hr::single_view<long>>,
             std::ranges::join_with_view<std::ranges::ref_view<their_row[2]>,
                                         std::ranges::single_view<long>>>();
}
using forward = kinds::walker<int, std::forward_iterator_tag>;
using two_ways = kinds::walker<int, std::bidirectional_iterator_tag>;
static_assert(is_like_std<int *, int *>());
static_assert(is_like_std<int *, const int *>());
static_assert(is_like_std<int *, forward>());
static_assert(is_like_std<two_ways, two_ways>());
static_assert(is_like_std<forward, int *>());
static_assert(
    is_like_std<kinds::walker<int, std::input_iterator_tag>, int *>());
#endif
} // namespace

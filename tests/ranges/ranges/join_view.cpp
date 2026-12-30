// All elements of the ranges in a range, one after the other.
// needs: c++20
#include "../../algorithms/kinds.hpp"

#include <headstart/array.hpp>
#include <headstart/ranges.hpp>
#include <headstart/string_view.hpp>
#include <headstart/utility.hpp>
#include <headstart/vector.hpp>

#include <iterator>
#include <type_traits>
#if _GLIBCXX_RELEASE >= 14 && !(defined(__clang__) && __clang_major__ < 17)
#include <ranges>
#define HEADSTART_ASKS_STD 1
#endif

namespace hs = headstart;
namespace views = hs::views;
using hs::detail::level;

namespace {
/// An end of another type than the iterators.
struct at_zero {
  template <class Tag>
  friend constexpr bool operator==(const kinds::walker<int, Tag> &it, at_zero) {
    return *it == 0;
  }
};

template <class Range> constexpr bool shows(Range &&range, auto... wanted) {
  const int all[] = {wanted..., 0};
  const int *next = all;
  for (int n : range) {
    if (next == all + sizeof...(wanted) || n != *next++) {
      return false;
    }
  }
  return next == all + sizeof...(wanted);
}

CONSTEXPR_TEST(ranges, join_takes_rows_of_each_kind) {
  int numbers[] = {1, 2, 3, 4};
  kinds::each<level::input>([&](auto make) {
    auto part = [&](int from, int to) {
      return hs::ranges::subrange(make(numbers + from), make(numbers + to));
    };
    decltype(part(0, 0)) rows[] = {part(0, 0), part(0, 2), part(2, 2),
                                   part(2, 2), part(2, 4), part(4, 4)};
    CHECK(shows(rows | views::join, 1, 2, 3, 4));
    CHECK(shows(views::join(rows), 1, 2, 3, 4));
  });
}

using row = hs::ranges::subrange<int *>;
CONSTEXPR_TEST(ranges, join_goes_through_each_kind) {
  int numbers[] = {1, 2, 3, 4};
  row rows[] = {row(numbers, numbers), row(numbers, numbers + 2),
                row(numbers + 2, numbers + 2), row(numbers + 2, numbers + 4),
                row(numbers, numbers)};
  kinds::each<level::input>([&](auto make) {
    auto part = [&](int from, int to) {
      return hs::ranges::subrange(make(rows + from), make(rows + to));
    };
    CHECK(shows(part(0, 5) | views::join, 1, 2, 3, 4));
    CHECK(shows(part(0, 2) | views::join, 1, 2));
    CHECK(shows(part(0, 1) | views::join));
    CHECK(shows(part(0, 0) | views::join));
  });
}

CONSTEXPR_TEST(ranges, join_goes_back) {
  int numbers[] = {1, 2, 3};
  kinds::each<level::bidirectional>([&](auto make) {
    auto part = [&](int from, int to) {
      return hs::ranges::subrange(make(numbers + from), make(numbers + to));
    };
    decltype(part(0, 0)) rows[] = {part(0, 0), part(0, 2), part(2, 2),
                                   part(2, 3), part(3, 3), part(3, 3)};
    auto all = hs::ranges::subrange(make(rows), make(rows + 6)) | views::join;
    auto it = all.end();
    CHECK_EQ(*--it, 3);
    CHECK_EQ(*it--, 3);
    CHECK_EQ(*it, 2);
    CHECK_EQ(*--it, 1);
    CHECK(it == all.begin());
    CHECK_EQ(*it++, 1);
    CHECK_EQ(*it, 2);
    CHECK_EQ(*++it, 3);
    CHECK(it != all.end());
    CHECK(++it == all.end());
    CHECK_EQ(all.front(), 1);
    CHECK_EQ(all.back(), 3);
  });
}

CONSTEXPR_TEST(ranges, join_ends_where_the_rows_say) {
  int numbers[] = {0, 1, 2, 0, 0, 3, 0};
  using walk = kinds::walker<int, hs::forward_iterator_tag>;
  const hs::ranges::subrange<walk, at_zero> rows[] = {
      {walk{numbers}, {}},
      {walk{numbers + 1}, {}},
      {walk{numbers + 4}, {}},
      {walk{numbers + 5}, {}},
  };
  auto all = rows | views::join;
  CHECK(shows(all, 1, 2, 3));
  static_assert(!hs::ranges::common_range<decltype(all)>);
  CHECK(all.begin() != all.end());
  CHECK(hs::ranges::next(all.begin(), 3) == hs::as_const(all).end());
}

/// Neither a copy nor a move of it compiles.
struct fixed {
  int numbers[2];
  constexpr explicit fixed(int n) : numbers{n, n + 1} {}
  fixed(const fixed &) = delete;
  fixed &operator=(const fixed &) = delete;
  ~fixed() = default;
  constexpr const int *begin() const { return numbers; }
  constexpr const int *end() const { return numbers + 2; }
};
CONSTEXPR_TEST(ranges, join_keeps_a_row_that_nobody_else_does) {
  const int numbers[] = {1, 5};
  int made = 0;
  auto all = numbers | views::transform([&made](int n) {
               ++made;
               return fixed(n);
             }) |
             views::join;
  CHECK_EQ(made, 0);
  CHECK(shows(all, 1, 2, 5, 6));
  CHECK_EQ(made, 2);
  auto it = all.begin();
  ++it;
  // The copy has no row of its own yet, and the first one still has its own.
  auto copy = all;
  CHECK_EQ(*copy.begin(), 1);
  CHECK_EQ(*it, 2);
  ++it;
  CHECK_EQ(*it, 5);
  CHECK_EQ(made, 5);
}
CONSTEXPR_20_TEST(ranges, join_makes_rows_with_memory) {
  const int sizes[] = {0, 2, 0, 1};
  auto rows = sizes | views::transform([](int n) {
                return hs::vector<int>(static_cast<hs::size_t>(n), n);
              });
  CHECK(shows(rows | views::join, 2, 2, 1));
}

struct point {
  int x = 0;
  int y = 0;
};
CONSTEXPR_TEST(ranges, join_gives_the_elements_themselves) {
  point rows[][2] = {{{1, 2}, {3, 4}}, {{5, 6}, {7, 8}}};
  auto all = rows | views::join;
  CHECK_EQ(all.begin()->y, 2);
  for (point &one : all) {
    ++one.x;
  }
  CHECK_EQ(rows[1][1].x, 8);
  const auto first = all.begin();
  const auto third = hs::ranges::next(first, 2);
  hs::ranges::iter_swap(first, third);
  CHECK_EQ(rows[0][0].y, 6);
  CHECK_EQ(rows[1][0].y, 2);
  static_assert(
      hs::is_same_v<decltype(hs::ranges::iter_move(first)), point &&>);
}

CONSTEXPR_TEST(ranges, join_can_be_constant) {
  const int rows[][2] = {{1, 2}, {3, 4}};
  const auto all = rows | views::join;
  CHECK(shows(all, 1, 2, 3, 4));
  CHECK_EQ(all.base().size(), 2U);

  using table = hs::array<hs::array<int, 2>, 2>;
  auto own = table{{{{1, 2}}, {{3, 4}}}} | views::join;
  hs::ranges::iterator_t<const decltype(own)> it = own.begin();
  CHECK(it == own.begin());
  CHECK(it == hs::as_const(own).begin());
  *own.begin() = 5;
  CHECK_EQ(*it, 5);
  CHECK_EQ(*++it, 2);
  CHECK_EQ(hs::as_const(own).back(), 4);
}

CONSTEXPR_TEST(ranges, join_goes_deeper_each_time) {
  const int cube[2][2][2] = {{{1, 2}, {3, 4}}, {{5, 6}, {7, 8}}};
  CHECK(shows(cube | views::join | views::join, 1, 2, 3, 4, 5, 6, 7, 8));
  CHECK(shows(views::join(views::join(cube)), 1, 2, 3, 4, 5, 6, 7, 8));
  const hs::string_view words[] = {"a", "", "bc"};
  CHECK(shows(words | views::join, 'a', 'b', 'c'));
  CHECK(shows(words | views::join |
                  views::filter([](char letter) { return letter != 'b'; }),
              'a', 'c'));
}

template <class R> using joined = decltype(hs::declval<R>() | views::join);
template <class R> using iterator_of = hs::ranges::iterator_t<joined<R>>;
template <class T, class Tag>
using walk = hs::ranges::subrange<kinds::walker<T, Tag>>;
template <class Outer, class Inner>
using both = iterator_of<walk<walk<int, Inner>, Outer>>;
using input = hs::input_iterator_tag;
using forward = hs::forward_iterator_tag;
using two_ways = hs::bidirectional_iterator_tag;
static_assert(hs::bidirectional_iterator<iterator_of<int (&)[2][2]>>);
static_assert(!hs::random_access_iterator<iterator_of<int (&)[2][2]>>);
static_assert(hs::bidirectional_iterator<both<two_ways, two_ways>>);
static_assert(hs::forward_iterator<both<forward, two_ways>>);
static_assert(!hs::bidirectional_iterator<both<forward, two_ways>>);
static_assert(hs::forward_iterator<both<two_ways, forward>>);
static_assert(!hs::bidirectional_iterator<both<two_ways, forward>>);
static_assert(hs::input_iterator<both<input, two_ways>>);
static_assert(!hs::forward_iterator<both<input, two_ways>>);
static_assert(hs::input_iterator<both<two_ways, input>>);
static_assert(!hs::forward_iterator<both<two_ways, input>>);
static_assert(!hs::ranges::range<const joined<walk<row, input>>>);
/// Nobody can go back into a row that doesn't know where it ends.
using ends_at_zero =
    hs::ranges::subrange<kinds::walker<int, two_ways>, at_zero>;
static_assert(hs::forward_iterator<iterator_of<ends_at_zero (&)[2]>>);
static_assert(!hs::bidirectional_iterator<iterator_of<ends_at_zero (&)[2]>>);
static_assert(hs::ranges::common_range<joined<int (&)[2][2]>>);
static_assert(!hs::ranges::sized_range<joined<int (&)[2][2]>>);
static_assert(
    std::is_same_v<
        std::iterator_traits<iterator_of<int (&)[2][2]>>::iterator_category,
        std::bidirectional_iterator_tag>);

template <class R>
concept joins = requires(R &&range) { static_cast<R &&>(range) | views::join; };
static_assert(joins<int (&)[3][3]>);
static_assert(!joins<int (&)[3]>);
static_assert(!joins<int>);

#if HEADSTART_ASKS_STD
template <class V> consteval auto levels() {
  using it = std::ranges::iterator_t<V>;
  if constexpr (requires { typename it::iterator_category; }) {
    return std::type_identity<std::pair<typename it::iterator_concept,
                                        typename it::iterator_category>>();
  } else {
    return std::type_identity<typename it::iterator_concept>();
  }
}
template <class R> consteval bool is_like_std() {
  using ours = decltype(hs::declval<R>() | views::join);
  using theirs = decltype(hs::declval<R>() | std::views::join);
  using it = std::ranges::iterator_t<ours>;
  using other = std::ranges::iterator_t<theirs>;
  static_assert(sizeof(it) <= sizeof(other));
  static_assert(
      std::is_same_v<decltype(levels<ours>()), decltype(levels<theirs>())>);
  static_assert(
      std::is_same_v<std::iter_value_t<it>, std::iter_value_t<other>>);
  static_assert(
      std::is_same_v<std::iter_reference_t<it>, std::iter_reference_t<other>>);
  static_assert(std::is_same_v<std::iter_difference_t<it>,
                               std::iter_difference_t<other>>);
  static_assert(std::ranges::common_range<ours> ==
                std::ranges::common_range<theirs>);
  static_assert(std::ranges::range<const ours> ==
                std::ranges::range<const theirs>);
  return true;
}
using rows_of = hs::vector<hs::vector<int>>;
static_assert(is_like_std<int (&)[2][2]>());
static_assert(is_like_std<rows_of &>());
static_assert(is_like_std<const rows_of &>());
static_assert(is_like_std<rows_of>());
static_assert(is_like_std<walk<row, std::input_iterator_tag>>());
static_assert(is_like_std<walk<row, std::forward_iterator_tag>>());
static_assert(is_like_std<hs::ranges::transform_view<
                  hs::ranges::ref_view<int[2]>,
                  decltype([](int n) { return hs::vector<int>(2U, n); })>>());
#endif
} // namespace

// The elements for which a function says yes.
// needs: c++20
#include "../../algorithms/kinds.hpp"

#include <headstart/array.hpp>
#include <headstart/ranges.hpp>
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
constexpr auto is_even = [](int n) { return n % 2 == 0; };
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

CONSTEXPR_TEST(ranges, filter_shows_what_the_function_wants) {
  int numbers[] = {1, 2, 3, 4, 6, 7, 0};
  kinds::each<level::input>([&](auto make) {
    hs::ranges::subrange part(make(numbers), make(numbers + 6));
    CHECK(shows(part | views::filter(is_even), 2, 4, 6));
    CHECK(shows(views::filter(part, is_even), 2, 4, 6));
    CHECK(shows(part | views::filter([](int n) { return n > 9; })));
    CHECK(shows(part | views::filter([](int) { return true; }), 1, 2, 3, 4, 6,
                7));
  });
  const auto until_zero = hs::ranges::subrange(
      kinds::walker<int, hs::forward_iterator_tag>{numbers}, at_zero());
  CHECK(shows(until_zero | views::filter(is_even), 2, 4, 6));
  CHECK(shows(numbers | views::filter(is_even) |
                  views::filter([](int n) { return n > 2; }),
              4, 6));
}

CONSTEXPR_TEST(ranges, filter_goes_back) {
  int numbers[] = {1, 2, 3, 4, 6, 7};
  kinds::each<level::bidirectional>([&](auto make) {
    hs::ranges::subrange part(make(numbers), make(numbers + 6));
    auto even = part | views::filter(is_even);
    auto it = even.end();
    CHECK_EQ(*--it, 6);
    CHECK_EQ(*it--, 6);
    CHECK_EQ(*it, 4);
    CHECK_EQ(*--it, 2);
    CHECK(it == even.begin());
    CHECK_EQ(*it++, 2);
    CHECK_EQ(kinds::place(it.base()), numbers + 3);
    CHECK_EQ(even.front(), 2);
    CHECK_EQ(even.back(), 6);
  });
}

struct point {
  int x = 0;
  int y = 0;
  constexpr bool is_high() const { return y > 1; }
};
CONSTEXPR_TEST(ranges, filter_takes_members) {
  point points[] = {{1, 1}, {2, 2}, {3, 3}};
  auto high = points | views::filter(&point::is_high);
  CHECK_EQ(high.begin()->x, 2);
  CHECK_EQ(high.back().x, 3);
  high.front().x = 7;
  CHECK_EQ(points[1].x, 7);
  CHECK(high.pred() == &point::is_high);
  CHECK_EQ(high.base().size(), 3U);
}

CONSTEXPR_TEST(ranges, filter_asks_once) {
  int asked = 0;
  const int numbers[] = {1, 3, 4, 5};
  auto even = numbers | views::filter([&asked](int n) {
                ++asked;
                return n % 2 == 0;
              });
  CHECK_EQ(asked, 0);
  CHECK_EQ(*even.begin(), 4);
  CHECK_EQ(asked, 3);
  CHECK_EQ(*even.begin(), 4);
  CHECK_EQ(asked, 3);
  // A copy may look at other elements, so it asks again.
  auto copy = even;
  CHECK_EQ(*copy.begin(), 4);
  CHECK_EQ(asked, 6);
  even = copy;
  CHECK_EQ(*even.begin(), 4);
  CHECK_EQ(asked, 9);
  auto moved = static_cast<decltype(even) &&>(even);
  CHECK_EQ(*moved.begin(), 4);
  CHECK_EQ(asked, 12);
  moved = static_cast<decltype(even) &&>(copy);
  CHECK_EQ(*moved.begin(), 4);
  CHECK_EQ(asked, 15);
}

CONSTEXPR_20_TEST(ranges, filter_moves_and_swaps_elements) {
  hs::vector<int> rows[] = {{1}, {}, {2, 3}};
  auto full =
      rows | views::filter([](const auto &row) { return !row.empty(); });
  const auto first = full.begin();
  const auto last = hs::ranges::next(first);
  hs::ranges::iter_swap(first, last);
  CHECK_EQ(rows[0].size(), 2U);
  const hs::vector<int> taken = hs::ranges::iter_move(first);
  CHECK_EQ(taken.size(), 2U);
  CHECK(rows[0].empty());
}

template <class V> using iterator_of = hs::ranges::iterator_t<V>;
template <class It>
using filtered =
    decltype(hs::ranges::subrange(hs::declval<It>(), hs::declval<It>()) |
             views::filter(is_even));
template <class Tag> using walks = filtered<kinds::walker<int, Tag>>;
static_assert(hs::input_iterator<iterator_of<walks<hs::input_iterator_tag>>>);
static_assert(
    !hs::forward_iterator<iterator_of<walks<hs::input_iterator_tag>>>);
static_assert(
    hs::forward_iterator<iterator_of<walks<hs::forward_iterator_tag>>>);
static_assert(
    !hs::bidirectional_iterator<iterator_of<walks<hs::forward_iterator_tag>>>);
static_assert(hs::bidirectional_iterator<iterator_of<filtered<int *>>>);
static_assert(!hs::random_access_iterator<iterator_of<filtered<int *>>>);
static_assert(!hs::ranges::sized_range<filtered<int *>>);
static_assert(!hs::ranges::range<const filtered<int *>>);
static_assert(hs::ranges::common_range<filtered<int *>>);
static_assert(std::bidirectional_iterator<iterator_of<filtered<int *>>>);
static_assert(
    std::is_same_v<
        std::iterator_traits<iterator_of<filtered<int *>>>::iterator_category,
        std::bidirectional_iterator_tag>);
// A function without data takes no room.
static_assert(sizeof(filtered<int *>) == 4 * sizeof(int *));

struct not_a_function {};
template <class R, class F>
concept filters = requires(R &&range, F &&f) {
  static_cast<R &&>(range) | views::filter(static_cast<F &&>(f));
};
static_assert(filters<int (&)[3], decltype(is_even)>);
static_assert(!filters<int (&)[3], not_a_function>);
static_assert(!filters<int, decltype(is_even)>);
static_assert(!filters<int (&&)[3], decltype(is_even)>);

#if HEADSTART_ASKS_STD
template <class R> consteval bool is_like_std() {
  using ours = decltype(hs::declval<R>() | views::filter(is_even));
  using theirs = decltype(hs::declval<R>() | std::views::filter(is_even));
  using it = std::ranges::iterator_t<ours>;
  using other = std::ranges::iterator_t<theirs>;
  static_assert(sizeof(it) == sizeof(other));
  static_assert(
      std::is_same_v<std::iter_value_t<it>, std::iter_value_t<other>>);
  static_assert(
      std::is_same_v<std::iter_reference_t<it>, std::iter_reference_t<other>>);
  static_assert(std::is_same_v<typename it::iterator_concept,
                               typename other::iterator_concept>);
  static_assert(
      std::is_same_v<typename std::iterator_traits<it>::iterator_category,
                     typename std::iterator_traits<other>::iterator_category>);
  static_assert(std::ranges::common_range<ours> ==
                std::ranges::common_range<theirs>);
  return true;
}
static_assert(is_like_std<int (&)[4]>());
static_assert(is_like_std<const hs::vector<int> &>());
static_assert(is_like_std<hs::vector<int>>());
// This one makes its elements, so for C++17 it can be read only once.
using made = decltype(hs::declval<int (&)[4]>() | views::transform(is_even));
static_assert(is_like_std<made &>());
#endif
} // namespace

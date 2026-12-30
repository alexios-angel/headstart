// A range from its end to its beginning.
// needs: c++20
#include "../../algorithms/kinds.hpp"
#include "like_std.hpp"

#include <headstart/ranges.hpp>
#include <headstart/span.hpp>
#include <headstart/utility.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;
namespace views = hs::views;
using hs::detail::level;

namespace {
/// The end of a row of numbers with a 0 behind them. It counts who asks.
struct at_zero {
  int *asked = nullptr;
  template <class Tag>
  friend constexpr bool operator==(const kinds::walker<int, Tag> &it,
                                   at_zero last) {
    ++*last.asked;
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

CONSTEXPR_TEST(ranges, reverse_begins_at_the_end) {
  int numbers[] = {1, 2, 3};
  kinds::each<level::bidirectional>([&](auto make) {
    hs::ranges::subrange part(make(numbers), make(numbers + 3));
    CHECK(shows(part | views::reverse, 3, 2, 1));
    CHECK(shows(views::reverse(part), 3, 2, 1));
    CHECK(shows(hs::ranges::subrange(make(numbers), make(numbers)) |
                views::reverse));
    const auto constant = hs::ranges::reverse_view(part);
    CHECK(shows(constant, 3, 2, 1));
    CHECK(constant.base().begin() == part.begin());
  });
  CHECK(shows(numbers | views::reverse | views::take(2), 3, 2));
  CHECK_EQ((numbers | views::reverse)[0], 3);
  CHECK_EQ((numbers | views::reverse).size(), 3U);
  for (int &n : numbers | views::reverse) {
    n *= 2;
  }
  CHECK(shows(numbers, 2, 4, 6));
}

CONSTEXPR_TEST(ranges, reverse_keeps_a_temporary_vector) {
#if (HEADSTART_GCC && HEADSTART_GCC < 11) ||                                   \
    (defined(__clang__) && __clang_major__ < 12)
  // There GCC 10 can't go back through a vector, and clang 11 ends one that a
  // function takes by value before the view is done with it.
  if (hs::is_constant_evaluated()) {
    return;
  }
#endif
  CHECK(shows(hs::vector<int>{1, 2, 3} | views::reverse, 3, 2, 1));
}

CONSTEXPR_TEST(ranges, reverse_walks_to_the_end_once) {
  int numbers[] = {1, 2, 3, 0};
  int asked = 0;
  auto part = hs::ranges::subrange(
      kinds::walker<int, hs::bidirectional_iterator_tag>{numbers},
      at_zero{&asked});
  auto all = part | views::reverse;
  CHECK(shows(all, 3, 2, 1));
  CHECK_EQ(asked, 4);
  CHECK(shows(all, 3, 2, 1));
  CHECK_EQ(asked, 4);
  static_assert(!hs::ranges::range<const decltype(all)>);
}

CONSTEXPR_TEST(ranges, reverse_twice_is_the_range_itself) {
  int numbers[] = {1, 2, 3};
  auto all = numbers | views::reverse | views::reverse;
  static_assert(std::is_same_v<decltype(all), hs::ranges::ref_view<int[3]>>);
  CHECK(all.begin() == numbers);

  using back = hs::reverse_iterator<int *>;
  const hs::ranges::subrange turned{back(numbers + 3), back(numbers)};
  const auto part = turned | views::reverse;
  static_assert(
      std::is_same_v<decltype(part), const hs::ranges::subrange<int *>>);
  CHECK(part.begin() == numbers);
  CHECK(part.end() == numbers + 3);

  using walk = kinds::walker<int, hs::bidirectional_iterator_tag>;
  using walk_back = hs::reverse_iterator<walk>;
  const hs::ranges::subrange walked{walk_back(walk{numbers + 3}),
                                    walk_back(walk{numbers})};
  CHECK(shows(walked | views::reverse, 1, 2, 3));
  const hs::ranges::subrange<walk_back, walk_back,
                             hs::ranges::subrange_kind::sized>
      counted{walk_back(walk{numbers + 3}), walk_back(walk{numbers}), 3U};
  const auto count = counted | views::reverse;
  static_assert(
      std::is_same_v<decltype(count),
                     const hs::ranges::subrange<
                         walk, walk, hs::ranges::subrange_kind::sized>>);
  CHECK_EQ(count.size(), 3U);
  CHECK(shows(count, 1, 2, 3));
}

template <class R>
concept turns =
    requires(R &&range) { static_cast<R &&>(range) | views::reverse; };
static_assert(turns<int (&)[3]>);
static_assert(!turns<int>);
static_assert(
    !turns<hs::ranges::subrange<kinds::walker<int, hs::forward_iterator_tag>>>);
static_assert(hs::ranges::borrowed_range<decltype(hs::declval<int (&)[3]>() |
                                                  views::reverse)>);

#if HEADSTART_ASKS_STD
template <class R>
constexpr bool is_like_std =
    like_std::are_alike<decltype(hs::declval<R>() | views::reverse),
                        decltype(hs::declval<R>() | std::views::reverse)>();
static_assert(is_like_std<int (&)[4]>);
static_assert(is_like_std<const hs::vector<int> &>);
static_assert(is_like_std<hs::vector<int>>);
static_assert(is_like_std<hs::ranges::subrange<
                  kinds::walker<int, std::bidirectional_iterator_tag>>>);
#endif
} // namespace

// The same value many times.
// needs: c++20
#include "../../algorithms/kinds.hpp"
#include "like_std.hpp"

#include <headstart/ranges.hpp>
#include <headstart/tuple.hpp>
#include <headstart/utility.hpp>

namespace hs = headstart;
namespace hr = headstart::ranges;
namespace views = hs::views;
using hs::same_as;

namespace {
struct point {
  int x = 0;
  int y = 0;
  constexpr point() = default;
  constexpr point(int a, int b) : x(a), y(b) {}
};
struct only_moved {
  int value = 0;
  constexpr explicit only_moved(int n) : value(n) {}
  constexpr only_moved(only_moved &&) = default;
  constexpr only_moved &operator=(only_moved &&) = default;
};
} // namespace

CONSTEXPR_TEST(ranges, repeat_shows_a_value_so_many_times) {
  int sum = 0;
  for (const int &n : views::repeat(7, 3)) {
    sum = sum * 10 + n;
  }
  CHECK_EQ(sum, 777);
  const auto three = views::repeat(7, 3);
  CHECK_EQ(three.size(), 3U);
  CHECK_EQ(three.end() - three.begin(), 3);
  CHECK_EQ(three[2], 7);
  CHECK(&three[0] == &three[1]);
  CHECK(views::repeat(7, 0).empty());
  CHECK(views::repeat(7, 0U).begin() == views::repeat(7, 0U).end());

  auto it = three.begin();
  CHECK(it + 2 < three.end() && it + 3 == three.end());
  CHECK(++it == three.begin() + 1 && --it == three.begin());
  it += 3;
  it -= 1;
  CHECK_EQ(it - three.begin(), 2);
  CHECK_EQ(it[-1], 7);
}

CONSTEXPR_TEST(ranges, repeat_can_go_on_for_ever) {
  const auto always = views::repeat(5);
  static_assert(same_as<decltype(always.end()), hs::unreachable_sentinel_t>);
  static_assert(!hr::sized_range<decltype(always)>);
  CHECK_EQ(*(always.begin() + 1'000'000), 5);
  int sum = 0;
  for (int n : always | views::take(4)) {
    sum += n;
  }
  CHECK_EQ(sum, 20);
}

CONSTEXPR_TEST(ranges, a_part_of_repeat_is_one_too) {
  static_assert(same_as<decltype(views::repeat(5) | views::take(4)),
                        hr::repeat_view<int, hs::ptrdiff_t>>);
  static_assert(same_as<decltype(views::repeat(5) | views::drop(4)),
                        hr::repeat_view<int>>);
  static_assert(same_as<decltype(views::repeat(5, 9) | views::take(4)),
                        hr::repeat_view<int, int>>);
  CHECK_EQ((views::repeat(5, 9) | views::take(4)).size(), 4U);
  CHECK_EQ((views::repeat(5, 3) | views::take(4)).size(), 3U);
  CHECK_EQ((views::repeat(5, 9) | views::drop(4)).size(), 5U);
  CHECK_EQ((views::repeat(5, 3) | views::drop(4)).size(), 0U);
  CHECK_EQ((views::repeat(5) | views::take(4))[3], 5);
}

CONSTEXPR_TEST(ranges, repeat_keeps_any_value) {
  auto one = views::repeat(only_moved(3), 2);
  CHECK_EQ(one[1].value, 3);
  auto other = hs::move(one);
  CHECK_EQ(other[0].value, 3);
  const hr::repeat_view<point, int> made(hs::piecewise_construct,
                                         hs::make_tuple(4, 5), hs::tuple(2));
  CHECK_EQ(made[1].x, 4);
  CHECK_EQ(made[1].y, 5);
  CHECK_EQ(made.size(), 2U);
  const hr::repeat_view<point> endless(hs::piecewise_construct,
                                       hs::make_tuple(4, 5));
  CHECK_EQ((*endless.begin()).y, 5);
  CHECK_EQ((*hr::repeat_view<point>().begin()).x, 0);
}

namespace {
template <class T, class Bound>
concept repeats =
    requires(T value, Bound bound) { views::repeat(value, bound); };
static_assert(repeats<int, long> && repeats<int, unsigned char>);
static_assert(!repeats<int, bool> && !repeats<int, double>);
static_assert(same_as<hr::range_difference_t<hr::repeat_view<int, short>>, //
                      short>);
static_assert(hr::random_access_range<hr::repeat_view<int, unsigned>>);

// A place can be too far for a distance. It still comes after all others.
CONSTEXPR_TEST(ranges, repeat_has_an_order_of_far_places) {
  constexpr unsigned long long count = (1ULL << 63U) + 5;
  const auto row = views::repeat(1, count + 1) | views::drop(1);
  CHECK(row.begin() < row.end() && !(row.end() < row.begin()));
  // GCC 10 finds no <=> here, since it calls this iterator private.
#if HEADSTART_SPACESHIP && HEADSTART_GCC != 10
  CHECK((row.begin() <=> row.end()) < 0 && (row.end() <=> row.begin()) > 0);
#endif
  CHECK_EQ(static_cast<unsigned long long>(row.end() - row.begin()), count);
  CHECK_EQ(row.end() - (row.begin() + 10), (1LL << 62U) + ((1LL << 62U) - 5));
}

#if HEADSTART_ASKS_STD && __cpp_lib_ranges_repeat
static_assert(like_std::are_alike<hr::repeat_view<int, int>,
                                  std::ranges::repeat_view<int, int>>());
static_assert(
    like_std::are_alike<hr::repeat_view<int>, std::ranges::repeat_view<int>>());
#endif
} // namespace

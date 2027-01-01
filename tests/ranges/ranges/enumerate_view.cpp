// Each element with its number.
// needs: c++20
#include "../../algorithms/kinds.hpp"
#include "digits.hpp"
#include "digits_of_tuples.hpp"
#include "like_std.hpp"

#include <headstart/ranges.hpp>
#include <headstart/utility.hpp>

namespace hs = headstart;
namespace hr = headstart::ranges;
namespace views = hs::views;
using hs::same_as;
using hs::detail::level;

CONSTEXPR_TEST(ranges, enumerate_counts_the_elements) {
  int numbers[] = {7, 8, 9};
  CHECK_EQ(digits_of_tuples(numbers | views::enumerate), 71829);
  CHECK_EQ(digits_of_tuples(views::enumerate(numbers)), 71829);
  CHECK_EQ(digits_of_tuples(views::empty<int> | views::enumerate), 0);
  CHECK_EQ((numbers | views::enumerate).size(), 3U);
  for (auto [n, number] : numbers | views::enumerate) {
    number -= static_cast<int>(n);
  }
  CHECK_EQ(digits(numbers), 777);
}

CONSTEXPR_TEST(ranges, enumerate_takes_ranges_of_each_kind) {
  int numbers[] = {7, 8, 9};
  kinds::each<level::input>([&](auto make) {
    const auto all = hr::subrange(make(numbers), make(numbers + 3));
    CHECK_EQ(digits_of_tuples(all | views::enumerate), 71829);
    const auto open = views::counted(make(numbers), 3);
    CHECK_EQ(digits_of_tuples(open | views::enumerate), 71829);
  });
  kinds::each<level::bidirectional>([&](auto make) {
    const auto all = views::counted(make(numbers), 3) | views::enumerate;
    auto it = all.begin();
    ++it;
    CHECK_EQ(digits_of_tuple(*++it), 29);
    CHECK_EQ(digits_of_tuple(*--it), 18);
    CHECK_EQ(it.index(), 1);
    CHECK_EQ(digits_of_tuple(*it--), 18);
    CHECK(it == all.begin());
  });
}

CONSTEXPR_TEST(ranges, enumerate_jumps) {
  int numbers[] = {5, 6, 7, 8};
  const auto all = numbers | views::enumerate;
  CHECK_EQ(digits_of_tuples(all | views::reverse), 38271605);
  auto it = all.end();
  CHECK_EQ(it.index(), 4);
  it -= 3;
  CHECK_EQ(digits_of_tuple(*it), 16);
  CHECK_EQ(digits_of_tuple(it[2]), 38);
  CHECK_EQ(digits_of_tuple(it[-1]), 5);
  it += 1;
  CHECK_EQ(digits_of_tuple(*it), 27);
  CHECK(all.begin() < it && it < all.end() && !(it < it));
  CHECK_EQ(it - all.begin(), 2);
  CHECK_EQ(all.begin() - it, -2);
  CHECK_EQ(*it.base(), 7);
}

CONSTEXPR_TEST(ranges, enumerate_knows_how_far_an_open_end_is) {
  int numbers[] = {5, 6, 7};
  const kinds::maker<hs::forward_iterator_tag> make;
  const auto all = views::counted(make(numbers), 3) | views::enumerate;
  CHECK_EQ(all.end() - all.begin(), 3);
  CHECK_EQ(all.begin() - all.end(), -3);
  CHECK_EQ(++all.begin() - all.begin(), 1);
}

CONSTEXPR_TEST(ranges, enumerate_can_be_constant) {
  auto one = views::single(7) | views::enumerate;
  const auto &constant = one;
  decltype(constant.begin()) it;
  it = one.begin();
  CHECK(it == constant.begin() && it != constant.end());
  CHECK_EQ(digits_of_tuples(constant), 7);
  CHECK_EQ(hs::get<1>(hr::iter_move(++it - 1)), 7);
}

namespace {
template <class R>
concept enumerates = requires(R range) { range | views::enumerate; };
static_assert(enumerates<hr::subrange<int *>> && !enumerates<int>);

using numbered = hr::enumerate_view<hr::subrange<int *>>;
using place = hr::iterator_t<numbered>;
static_assert(same_as<hs::iter_value_t<place>, hs::tuple<hs::ptrdiff_t, int>>);
static_assert(
    same_as<hs::iter_reference_t<place>, hs::tuple<hs::ptrdiff_t, int &>>);
static_assert(same_as<hs::iter_rvalue_reference_t<place>,
                      hs::tuple<hs::ptrdiff_t, int &&>>);
static_assert(hr::random_access_range<numbered> && hr::common_range<numbered>);
static_assert(noexcept(hr::iter_move(hs::declval<place &>())));
static_assert(hr::borrowed_range<numbered>);
static_assert(!hr::borrowed_range<hr::enumerate_view<hr::single_view<int>>>);

// A place can be too far for a distance. It still comes after all others.
CONSTEXPR_TEST(ranges, enumerate_has_an_order_of_far_places) {
  constexpr unsigned long long count = (1ULL << 63U) + 5;
  const auto row = views::enumerate(views::iota(0ULL, count));
  CHECK(row.begin() < row.end() && !(row.end() < row.begin()));
  // GCC 10 finds no <=> here, since it calls this iterator private.
#if HEADSTART_SPACESHIP && HEADSTART_GCC != 10
  CHECK((row.begin() <=> row.end()) < 0 && (row.end() <=> row.begin()) > 0);
#endif
  CHECK_EQ(static_cast<unsigned long long>(row.end() - row.begin()), count);
  CHECK_EQ(row.end() - (row.begin() + 10), (1LL << 62U) + ((1LL << 62U) - 5));
}

#if HEADSTART_ASKS_STD && __cpp_lib_ranges_enumerate
template <class It, class Last = It> consteval bool is_like_std() {
  return like_std::have_alike_parts<
      hr::enumerate_view<hr::subrange<It, Last>>,
      std::ranges::enumerate_view<std::ranges::subrange<It, Last>>>();
}
static_assert(is_like_std<int *>());
static_assert(is_like_std<kinds::walker<int, std::forward_iterator_tag>>());
static_assert(
    is_like_std<kinds::walker<int, std::bidirectional_iterator_tag>>());
static_assert(is_like_std<int *, std::unreachable_sentinel_t>());
#endif
} // namespace

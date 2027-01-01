// Values that follow one another.
// needs: c++20
#include "../../algorithms/kinds.hpp"
#include "like_std.hpp"

#include <headstart/limits.hpp>
#include <headstart/ranges.hpp>

namespace hs = headstart;
namespace views = hs::views;

namespace {
template <class Range> constexpr bool shows(Range &&range, auto... wanted) {
  const long long all[] = {wanted..., 0};
  const long long *next = all;
  for (auto n : range) {
    if (next == all + sizeof...(wanted) || n != *next++) {
      return false;
    }
  }
  return next == all + sizeof...(wanted);
}
template <class T> constexpr T largest = hs::numeric_limits<T>::max();
template <class T> constexpr T smallest = hs::numeric_limits<T>::min();

CONSTEXPR_TEST(ranges, iota_counts) {
  CHECK(shows(views::iota(1, 5), 1, 2, 3, 4));
  CHECK(shows(views::iota(3, 3)));
  CHECK(shows(views::iota(-2, 2), -2, -1, 0, 1));
  CHECK(shows(views::iota(1) | views::take(3), 1, 2, 3));
  CHECK(shows(views::iota('a', 'c'), 'a', 'b'));
  CHECK(shows(views::indices(3U), 0, 1, 2));
  CHECK(shows(views::iota(1, 5L), 1, 2, 3, 4));
  CHECK(views::iota(3, 3).empty());
  CHECK(!views::iota(3).empty());
}

CONSTEXPR_TEST(ranges, iota_knows_its_size) {
  CHECK_EQ(views::iota(-2, 3).size(), 5U);
  CHECK_EQ(views::iota(-3, -1).size(), 2U);
  CHECK_EQ(views::iota(2U, 5U).size(), 3U);
  CHECK_EQ(views::iota(-2, 3LL).size(), 5U);
  CHECK_EQ(views::iota(smallest<int>, largest<int>).size(), largest<unsigned>);
  CHECK_EQ(views::iota(smallest<long long>, largest<long long>).size(),
           largest<unsigned long long>);
  CHECK_EQ((hs::ranges::iota_view<int, unsigned long long>(-1, 4U).size()), 5U);
  static_assert(!hs::ranges::sized_range<decltype(views::iota(1))>);
}

CONSTEXPR_TEST(ranges, iota_jumps) {
  const auto numbers = views::iota(10, 20);
  auto it = numbers.begin();
  CHECK_EQ(it[4], 14);
  CHECK_EQ(*(it + 3), 13);
  CHECK_EQ(*(3 + it), 13);
  CHECK_EQ(*(numbers.end() - 1), 19);
  it += 5;
  CHECK_EQ(*it, 15);
  it -= 2;
  CHECK_EQ(*it--, 13);
  CHECK_EQ(*it++, 12);
  CHECK_EQ(it - numbers.begin(), 3);
  CHECK_EQ(numbers.begin() - it, -3);
  CHECK(numbers.begin() < it && it > numbers.begin());
  CHECK(numbers.begin() <= it && it >= numbers.begin());
#if HEADSTART_SPACESHIP
  CHECK((numbers.begin() <=> it) < 0);
#endif
  CHECK_EQ(numbers.back(), 19);
  CHECK_EQ(numbers[2], 12);
}

CONSTEXPR_TEST(ranges, iota_has_room_for_each_distance) {
  const auto all = views::iota(smallest<int>, largest<int>);
  CHECK_EQ(all.end() - all.begin(), 4294967295LL);
  CHECK_EQ(all.begin() - all.end(), -4294967295LL);
  CHECK_EQ(*(all.begin() + 4294967295LL), largest<int>);
  const auto positive = views::iota(0U, largest<unsigned>);
  CHECK_EQ(positive.begin() - positive.end(), -4294967295LL);
  CHECK_EQ(*(positive.end() + -4294967295LL), 0U);
  CHECK_EQ(*(positive.end() - 4294967295LL), 0U);
  const auto large = views::iota(0ULL, 10ULL);
  CHECK_EQ(large.begin() - large.end(), -10);
  CHECK_EQ(*(large.end() - 4), 6U);
  CHECK_EQ(*(large.end() + -4), 6U);
}

/// The distance of these comes out below 0. It leads from one end to the other
/// nevertheless.
CONSTEXPR_TEST(ranges, iota_goes_around_if_a_distance_is_too_large) {
  const auto check = [](auto numbers) {
    const auto far = numbers.end() - numbers.begin();
    CHECK(numbers.begin() + far == numbers.end());
    CHECK(numbers.end() - far == numbers.begin());
    CHECK(numbers.end() + (numbers.begin() - numbers.end()) == numbers.begin());
  };
  check(views::iota(smallest<long long>, largest<long long>));
  check(views::iota(smallest<long long>, 0LL));
  check(views::iota(0ULL, largest<unsigned long long>));
}

/// More numbers than a distance can say are more than enough, too.
CONSTEXPR_TEST(ranges, a_part_of_very_many_numbers_is_as_long_as_it_says) {
  const auto all = views::iota(smallest<long long>, largest<long long>);
  constexpr long long first = smallest<long long>;
  CHECK(shows(all | views::take(2), first, first + 1));
  CHECK(shows(all | views::drop(3) | views::take(1), first + 3));
  CHECK(shows(all | views::reverse | views::take(1), largest<long long> - 1));
  const auto positive =
      views::iota(0ULL, (largest<unsigned long long> / 2) + 9);
  CHECK_EQ((positive | views::take(5)).size(), 5U);
  CHECK_EQ((positive | views::drop(5)).front(), 5U);
  const auto doubled = views::transform([](auto n) { return 2 * n; });
  CHECK_EQ((positive | doubled | views::take(5)).back(), 8U);
}

CONSTEXPR_TEST(ranges, iota_goes_along_pointers) {
  int numbers[] = {1, 2, 3};
  auto places = views::iota(numbers + 0, numbers + 3);
  CHECK_EQ(places.size(), 3U);
  CHECK(places[1] == numbers + 1);
  CHECK(*places.begin() == numbers);
  kinds::each<hs::detail::level::input>([&](auto make) {
    int sum = 0;
    for (const auto &it : views::iota(make(numbers), make(numbers + 3))) {
      sum += *it;
    }
    CHECK_EQ(sum, 6);
  });
}

CONSTEXPR_TEST(ranges, a_part_of_iota_is_iota) {
  auto first = views::iota(1, 9) | views::take(3);
  static_assert(
      std::is_same_v<decltype(first), hs::ranges::iota_view<int, int>>);
  CHECK(shows(first, 1, 2, 3));
  CHECK(shows(views::iota(1, 3) | views::take(9), 1, 2));
  auto rest = views::iota(1, 9L) | views::drop(5);
  static_assert(
      std::is_same_v<decltype(rest), hs::ranges::iota_view<int, long>>);
  CHECK(shows(rest, 6, 7, 8));
  CHECK(shows(views::iota(1, 3) | views::drop(9)));
}

CONSTEXPR_TEST(ranges, iota_is_made_of_its_ends) {
  using whole = hs::ranges::iota_view<int, int>;
  const auto all = views::iota(1, 9);
  CHECK(shows(whole(all.begin() + 5, all.end()), 6, 7, 8));
  using endless = hs::ranges::iota_view<int>;
  const auto from = views::iota(4);
  CHECK_EQ(*endless(from.begin() + 1, from.end()).begin(), 5);
  using mixed = hs::ranges::iota_view<int, long>;
  const mixed some(1, 4L);
  CHECK(shows(mixed(some.begin() + 1, some.end()), 2, 3));
  int numbers[] = {1, 2, 3};
  const hs::ranges::iota_view<int *, const int *> places(numbers, numbers + 3);
  CHECK_EQ(places.end() - places.begin(), 3);
  CHECK_EQ(places.begin() - places.end(), -3);
  CHECK_EQ(places.size(), 3U);
}

template <class... T>
concept counts = requires(T... value) { views::iota(value...); };
static_assert(counts<int, long>);
static_assert(!counts<int, unsigned>);
static_assert(!counts<int, int *>);
static_assert(hs::ranges::borrowed_range<decltype(views::iota(1, 2))>);
static_assert(hs::ranges::common_range<decltype(views::iota(1, 2))>);
static_assert(!hs::ranges::common_range<decltype(views::iota(1, 2L))>);
static_assert(sizeof(views::iota(1)) == sizeof(int));

#if HEADSTART_ASKS_STD
template <class... T>
constexpr bool is_like_std =
    like_std::are_alike<decltype(views::iota(hs::declval<T>()...)),
                        decltype(std::views::iota(hs::declval<T>()...))>();
static_assert(is_like_std<int>);
static_assert(is_like_std<int, int>);
static_assert(is_like_std<int, long>);
static_assert(is_like_std<unsigned, unsigned>);
static_assert(is_like_std<short, short>);
static_assert(is_like_std<int *, int *>);
static_assert(is_like_std<kinds::walker<int, std::forward_iterator_tag>>);
static_assert(is_like_std<kinds::walker<int, std::bidirectional_iterator_tag>>);
#endif
} // namespace

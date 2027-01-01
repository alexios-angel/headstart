// Neighbors as a tuple.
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

CONSTEXPR_TEST(ranges, adjacent_shows_so_many_neighbors) {
  int numbers[] = {1, 2, 3, 4};
  CHECK_EQ(digits_of_tuples(numbers | views::pairwise), 122334);
  CHECK_EQ(digits_of_tuples(numbers | views::adjacent<1>), 1234);
  CHECK_EQ(digits_of_tuples(views::adjacent<3>(numbers)), 123234);
  CHECK_EQ(digits_of_tuples(numbers | views::adjacent<4>), 1234);
  CHECK_EQ(digits_of_tuples(numbers | views::adjacent<5>), 0);
  CHECK((numbers | views::adjacent<0>).empty());
  CHECK_EQ((numbers | views::adjacent<1>).size(), 4U);
  CHECK_EQ((numbers | views::adjacent<3>).size(), 2U);
  CHECK_EQ((numbers | views::adjacent<4>).size(), 1U);
  CHECK_EQ((numbers | views::adjacent<5>).size(), 0U);
  CHECK_EQ((numbers | views::adjacent<9>).size(), 0U);
}

/// A distance can't say how far it is from the end of this row to its
/// beginning.
CONSTEXPR_TEST(ranges, adjacent_goes_back_from_the_end_of_a_long_row) {
  const auto pairs = views::iota(0ULL, ~0ULL) | views::pairwise;
  CHECK_EQ(hs::get<0>(pairs.back()), ~0ULL - 2);
  CHECK_EQ(hs::get<1>(pairs.back()), ~0ULL - 1);
}

CONSTEXPR_TEST(ranges, adjacent_takes_ranges_of_each_kind) {
  int numbers[] = {1, 2, 3};
  constexpr int pairs[] = {0, 0, 12, 1223};
  constexpr int threes[] = {0, 0, 0, 123};
  kinds::each<level::forward>([&](auto make) {
    for (int size = 0; size < 4; ++size) {
      const auto all = hr::subrange(make(numbers), make(numbers + size));
      CHECK_EQ(digits_of_tuples(all | views::pairwise), pairs[size]);
      CHECK_EQ(digits_of_tuples(all | views::adjacent<3>), threes[size]);
      const auto open = views::counted(make(numbers), size);
      CHECK_EQ(digits_of_tuples(open | views::pairwise), pairs[size]);
      CHECK_EQ(digits_of_tuples(open | views::adjacent<3>), threes[size]);
    }
  });
}

CONSTEXPR_TEST(ranges, adjacent_goes_back) {
  int numbers[] = {1, 2, 3, 4};
  constexpr int wanted[] = {0, 0, 12, 2312, 342312};
  kinds::each<level::bidirectional>([&](auto make) {
    for (int size = 0; size < 5; ++size) {
      const auto all = hr::subrange(make(numbers), make(numbers + size));
      CHECK_EQ(digits_of_tuples(all | views::pairwise | views::reverse),
               wanted[size]);
    }
    const auto open = views::counted(make(numbers), 4) | views::adjacent<3>;
    auto it = open.begin();
    CHECK_EQ(digits_of_tuple(*++it), 234);
    CHECK_EQ(digits_of_tuple(*--it), 123);
  });
}

CONSTEXPR_TEST(ranges, adjacent_jumps) {
  int numbers[] = {1, 2, 3, 4, 5};
  const auto pairs = numbers | views::pairwise;
  auto it = pairs.end();
  CHECK_EQ(it - pairs.begin(), 4);
  it -= 3;
  CHECK_EQ(digits_of_tuple(*it), 23);
  CHECK_EQ(digits_of_tuple(it[2]), 45);
  CHECK_EQ(digits_of_tuple(it[-1]), 12);
  it += 1;
  CHECK_EQ(digits_of_tuple(*it), 34);
  CHECK(pairs.begin() < it && it < pairs.end() && !(it < it));

  const kinds::maker<hs::forward_iterator_tag> make;
  const auto open = views::counted(make(numbers), 5) | views::adjacent<3>;
  CHECK_EQ(open.end() - open.begin(), 3);
  CHECK_EQ(open.begin() - open.end(), -3);
  CHECK_EQ(++open.begin() - open.begin(), 1);
}

CONSTEXPR_TEST(ranges, adjacent_gives_the_elements_themselves) {
  int numbers[] = {1, 2, 3};
  for (auto [one, next] : numbers | views::pairwise) {
    next += one;
  }
  CHECK_EQ(digits(numbers), 136);
  const auto pairs = numbers | views::pairwise;
  hr::iter_swap(pairs.begin(), pairs.begin() + 1);
  CHECK_EQ(digits(numbers), 361);
  CHECK_EQ(digits_of_tuple(hr::iter_move(pairs.begin())), 36);
}

CONSTEXPR_TEST(ranges, adjacent_can_be_constant) {
  auto one = views::single(7) | views::adjacent<1>;
  const auto &constant = one;
  decltype(constant.begin()) it;
  it = one.begin();
  CHECK(it == constant.begin() && it != constant.end());
  CHECK_EQ(digits_of_tuples(constant), 7);
}

namespace {
template <class R>
concept has_pairs = requires(R range) { range | views::pairwise; };
static_assert(has_pairs<hr::subrange<int *>> && !has_pairs<int>);
static_assert(
    !has_pairs<hr::subrange<kinds::walker<int, std::input_iterator_tag>>>);

using pairs_of = hr::adjacent_view<hr::subrange<int *>, 2>;
using place = hr::iterator_t<pairs_of>;
static_assert(same_as<hs::iter_value_t<place>, hs::tuple<int, int>>);
static_assert(same_as<hs::iter_reference_t<place>, hs::tuple<int &, int &>>);
static_assert(hr::random_access_range<pairs_of> && hr::common_range<pairs_of>);
static_assert(hr::borrowed_range<pairs_of>);
static_assert(!hr::borrowed_range<hr::adjacent_view<hr::single_view<int>, 2>>);

#if HEADSTART_ASKS_STD && __cpp_lib_ranges_zip
template <class It, class Last = It> consteval bool is_like_std() {
  return like_std::have_alike_parts<
      hr::adjacent_view<hr::subrange<It, Last>, 2>,
      std::ranges::adjacent_view<std::ranges::subrange<It, Last>, 2>>();
}
static_assert(is_like_std<int *>());
static_assert(is_like_std<kinds::walker<int, std::forward_iterator_tag>>());
static_assert(
    is_like_std<kinds::walker<int, std::bidirectional_iterator_tag>>());
static_assert(is_like_std<int *, std::unreachable_sentinel_t>());
#endif
} // namespace

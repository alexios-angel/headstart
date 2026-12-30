// One part of each element: keys, values and the others.
// needs: c++20
#include "../../algorithms/kinds.hpp"
#include "like_std.hpp"

#include <headstart/array.hpp>
#include <headstart/ranges.hpp>
#include <headstart/tuple.hpp>
#include <headstart/utility.hpp>
#include <headstart/vector.hpp>

#include <array>
#include <utility>

namespace hs = headstart;
namespace views = hs::views;
using hs::detail::level;

namespace {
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

CONSTEXPR_TEST(ranges, elements_shows_one_part) {
  hs::pair<int, char> pairs[] = {{1, 'a'}, {2, 'b'}, {3, 'c'}};
  kinds::each<level::input>([&](auto make) {
    hs::ranges::subrange part(make(pairs), make(pairs + 3));
    CHECK(shows(part | views::keys, 1, 2, 3));
    CHECK(shows(part | views::values, 'a', 'b', 'c'));
    CHECK(shows(views::elements<1>(part), 'a', 'b', 'c'));
    const auto constant = part | views::keys;
    CHECK(shows(constant, 1, 2, 3));
    CHECK(constant.base().begin() == part.begin());
  });
}

CONSTEXPR_TEST(ranges, elements_can_be_changed) {
  hs::pair<int, char> pairs[] = {{1, 'a'}, {2, 'b'}};
  for (int &key : pairs | views::keys) {
    key += 5;
  }
  CHECK_EQ(pairs[1].first, 7);
  auto keys = pairs | views::keys;
  keys[0] = 9;
  CHECK_EQ(pairs[0].first, 9);
  CHECK_EQ(keys.size(), 2U);
  CHECK_EQ(keys.end() - keys.begin(), 2);
  CHECK(keys.begin().base() == pairs);
  CHECK(keys.begin() + 1 < keys.end());
}

CONSTEXPR_TEST(ranges, elements_takes_all_that_has_parts) {
  const hs::tuple<int, int, int> three[] = {{1, 2, 3}, {4, 5, 6}};
  CHECK(shows(three | views::elements<2>, 3, 6));
  const hs::array<int, 2> rows[] = {{{1, 2}}, {{3, 4}}};
  CHECK(shows(rows | views::values, 2, 4));
  const std::pair<int, int> pairs[] = {{1, 2}, {3, 4}};
  CHECK(shows(pairs | views::keys, 1, 3));
}

CONSTEXPR_TEST(ranges, elements_of_values_are_values) {
  const int numbers[] = {1, 2, 3};
  auto squares = numbers | views::transform([](int n) {
                   return hs::pair<int, int>(n, n * n);
                 });
  auto all = squares | views::values;
  static_assert(std::is_same_v<decltype(*all.begin()), int>);
  CHECK(shows(all, 1, 4, 9));
  CHECK_EQ(all[2], 9);
}

CONSTEXPR_TEST(ranges, elements_stops_at_another_end) {
  hs::pair<int, char> pairs[] = {{1, 'a'}, {2, 'b'}, {3, 'c'}};
  auto part = hs::ranges::subrange(hs::counted_iterator(pairs + 0, 2),
                                   hs::default_sentinel);
  auto all = part | views::keys;
  CHECK(shows(all, 1, 2));
  static_assert(!hs::ranges::common_range<decltype(all)>);
  CHECK_EQ(all.end() - all.begin(), 2);
  CHECK_EQ(all.size(), 2U);
}

template <class R, size_t N>
concept takes =
    requires(R &&range) { static_cast<R &&>(range) | views::elements<N>; };
using pairs_of = hs::pair<int, char> (&)[2];
static_assert(takes<pairs_of, 1>);
static_assert(!takes<pairs_of, 2>);
static_assert(!takes<int (&)[2], 0>);
static_assert(!takes<hs::pair<int, char>, 0>);
static_assert(
    hs::ranges::borrowed_range<
        hs::ranges::keys_view<hs::ranges::ref_view<hs::pair<int, char>[2]>>>);
static_assert(std::is_same_v<decltype(hs::declval<pairs_of>() | views::keys),
                             hs::ranges::keys_view<views::all_t<pairs_of>>>);
static_assert(std::is_same_v<decltype(hs::declval<pairs_of>() | views::values),
                             hs::ranges::values_view<views::all_t<pairs_of>>>);

#if HEADSTART_ASKS_STD
template <class R, size_t N>
constexpr bool is_like_std =
    like_std::are_alike<decltype(hs::declval<R>() | views::elements<N>),
                        decltype(hs::declval<R>() | std::views::elements<N>)>();
using std_pair = std::pair<int, char>;
#if HEADSTART_STD_MAKES_TUPLES
static_assert(is_like_std<std_pair (&)[4], 0>);
static_assert(is_like_std<const std_pair (&)[4], 1>);
#endif
static_assert(is_like_std<const hs::vector<std_pair> &, 1>);
static_assert(is_like_std<hs::vector<std_pair>, 1>);
static_assert(
    is_like_std<
        hs::ranges::subrange<kinds::walker<std_pair, std::input_iterator_tag>>,
        0>);
static_assert(
    is_like_std<hs::ranges::subrange<
                    kinds::walker<std_pair, std::bidirectional_iterator_tag>>,
                0>);
static_assert(is_like_std<hs::ranges::transform_view<
                              hs::ranges::ref_view<int[2]>,
                              decltype([](int n) { return std_pair(n, 'a'); })>,
                          0>);
#endif
} // namespace

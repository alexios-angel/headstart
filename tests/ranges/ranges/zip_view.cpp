// Several ranges side by side.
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

CONSTEXPR_TEST(ranges, zip_is_as_long_as_the_shortest_range) {
  int one[] = {1, 2, 3};
  const int other[] = {4, 5, 6, 7};
  CHECK_EQ(digits_of_tuples(views::zip(one, other)), 142536);
  CHECK_EQ(digits_of_tuples(views::zip(other, one)), 415263);
  CHECK_EQ(digits_of_tuples(views::zip(one)), 123);
  CHECK_EQ(digits_of_tuples(views::zip(one, other, views::iota(7))), 147258369);
  CHECK_EQ(digits_of_tuples(views::zip(one, views::empty<int>)), 0);
  CHECK(views::zip().empty());
  CHECK_EQ(views::zip(one, other).size(), 3U);
  CHECK_EQ(views::zip(other, one).size(), 3U);
  CHECK_EQ(views::zip(one, views::empty<int>).size(), 0U);
  // This view has to look for its beginning, so it is no range if constant.
  auto late = one | views::drop_while([](int n) { return n < 2; });
  CHECK_EQ(views::zip(late, other).size(), 2U);
}

CONSTEXPR_TEST(ranges, zip_takes_ranges_of_each_kind) {
  int one[] = {1, 2, 3};
  int other[] = {4, 5};
  kinds::each<level::input>([&](auto make) {
    const auto all = hr::subrange(make(one), make(one + 3));
    const auto open = views::counted(make(other), 2);
    CHECK_EQ(digits_of_tuples(views::zip(all, other)), 1425);
    CHECK_EQ(digits_of_tuples(views::zip(other, all)), 4152);
    CHECK_EQ(digits_of_tuples(views::zip(all, all)), 112233);
    CHECK_EQ(digits_of_tuples(views::zip(all, open)), 1425);
    CHECK_EQ(digits_of_tuples(views::zip(open, all, open)), 414525);
  });
}

CONSTEXPR_TEST(ranges, zip_goes_back) {
  int one[] = {1, 2, 3};
  int other[] = {4, 5, 6, 7};
  kinds::each<level::bidirectional>([&](auto make) {
    const auto both = views::zip(hr::subrange(make(one), make(one + 3)),
                                 hr::subrange(make(other), make(other + 4)));
    auto it = both.begin();
    ++it;
    CHECK_EQ(digits_of_tuple(*++it), 36);
    CHECK_EQ(digits_of_tuple(*--it), 25);
    CHECK_EQ(digits_of_tuple(*it--), 25);
    CHECK(it == both.begin());
  });
}

CONSTEXPR_TEST(ranges, zip_jumps) {
  int one[] = {1, 2, 3};
  int other[] = {4, 5, 6, 7};
  const auto both = views::zip(one, other);
  // The end is as far from the beginning in both of them.
  CHECK_EQ(digits_of_tuples(both | views::reverse), 362514);
  auto it = both.end();
  CHECK_EQ(it - both.begin(), 3);
  it -= 2;
  CHECK_EQ(digits_of_tuple(*it), 25);
  CHECK_EQ(digits_of_tuple(it[1]), 36);
  CHECK_EQ(digits_of_tuple(it[-1]), 14);
  it += 1;
  CHECK_EQ(digits_of_tuple(*it), 36);
  CHECK(both.begin() < it && it < both.end() && !(it < it));
  CHECK_EQ(digits_of_tuple(both[2]), 36);
}

CONSTEXPR_TEST(ranges, zip_knows_how_far_the_nearest_end_is) {
  int one[] = {1, 2, 3};
  int other[] = {4, 5, 6, 7};
  const auto measure = [&](auto make) {
    const auto both = views::zip(views::counted(make(other), 4),
                                 views::counted(make(one), 3));
    CHECK_EQ(both.end() - both.begin(), 3);
    CHECK_EQ(both.begin() - both.end(), -3);
    CHECK_EQ(++both.begin() - both.begin(), 1);
    CHECK_EQ(both.begin() - ++both.begin(), -1);
  };
  measure(kinds::maker<hs::forward_iterator_tag>());
  measure(kinds::maker<hs::bidirectional_iterator_tag>());
}

CONSTEXPR_TEST(ranges, zip_gives_the_elements_themselves) {
  int one[] = {1, 2};
  int other[] = {3, 5};
  for (auto [a, b] : views::zip(one, other)) {
    a += b;
  }
  CHECK_EQ(digits(one), 47);
  const auto both = views::zip(one, other);
  hr::iter_swap(both.begin(), both.begin() + 1);
  CHECK_EQ(digits(one), 74);
  CHECK_EQ(digits(other), 53);
  CHECK_EQ(digits_of_tuple(hr::iter_move(both.begin())), 75);
}

CONSTEXPR_TEST(ranges, zip_can_be_constant) {
  // One of them has other iterators then, and the other one has an end that is
  // no iterator.
  auto both = views::zip(views::single(7), views::iota(1));
  const auto &constant = both;
  decltype(constant.begin()) it;
  it = both.begin();
  CHECK(it == constant.begin() && it != constant.end() && it != both.end());
  CHECK(both.begin() != constant.end() && both.begin() != both.end());
  ++it;
  CHECK(it == constant.end() && it == both.end());
  decltype(constant.end()) last;
  last = both.end();
  CHECK(it == last && constant.begin() != last);
  CHECK_EQ(digits_of_tuples(constant), 71);
}

namespace {
template <class... R>
concept zips = requires(R... ranges) { views::zip(ranges...); };
static_assert(zips<hr::subrange<int *>> && !zips<int>);
static_assert(!zips<hr::subrange<int *>, int>);

using two = hr::zip_view<hr::subrange<int *>, hr::subrange<const char *>>;
using place = hr::iterator_t<two>;
static_assert(same_as<hs::iter_value_t<place>, hs::tuple<int, char>>);
static_assert(
    same_as<hs::iter_reference_t<place>, hs::tuple<int &, const char &>>);
static_assert(same_as<hs::iter_rvalue_reference_t<place>,
                      hs::tuple<int &&, const char &&>>);
static_assert(same_as<hs::iter_common_reference_t<place>,
                      hs::tuple<int &, const char &>>);
static_assert(hr::random_access_range<two> && hr::common_range<two>);
static_assert(noexcept(hr::iter_move(hs::declval<place &>())));
using writes = hr::iterator_t<hr::zip_view<hr::subrange<int *>>>;
static_assert(noexcept(hr::iter_swap(writes(), writes())));
static_assert(hr::borrowed_range<two>);
static_assert(!hr::borrowed_range<
              hr::zip_view<hr::subrange<int *>, hr::single_view<int>>>);
static_assert(same_as<decltype(hr::zip_view(hs::declval<int (&)[2]>())),
                      hr::zip_view<hr::ref_view<int[2]>>>);

#if HEADSTART_ASKS_STD
static_assert(std::random_access_iterator<place>);
#endif
#if HEADSTART_ASKS_STD && HEADSTART_STD_MAKES_TUPLES && __cpp_lib_ranges_zip
template <class... It> consteval bool is_like_std() {
  return like_std::have_alike_parts<
      hr::zip_view<hr::subrange<It>...>,
      std::ranges::zip_view<std::ranges::subrange<It>...>>();
}
template <class Tag> using walks = kinds::walker<int, Tag>;
static_assert(is_like_std<int *>() && is_like_std<int *, const char *>());
static_assert(is_like_std<walks<std::input_iterator_tag>>());
static_assert(is_like_std<int *, walks<std::input_iterator_tag>>());
static_assert(is_like_std<walks<std::forward_iterator_tag>>());
static_assert(is_like_std<int *, walks<std::forward_iterator_tag>>());
static_assert(is_like_std<walks<std::bidirectional_iterator_tag>>());
static_assert(is_like_std<walks<std::bidirectional_iterator_tag>, int *>());
static_assert(is_like_std<walks<std::random_access_iterator_tag>, int *>());
#endif
} // namespace

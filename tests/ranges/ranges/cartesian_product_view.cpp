// Each element of a range with each element of others.
// needs: c++20
#include "../../algorithms/kinds.hpp"
#include "digits.hpp"
#include "digits_of_tuples.hpp"
#include "like_std.hpp"

#include <headstart/compare.hpp>
#include <headstart/limits.hpp>
#include <headstart/ranges.hpp>
#include <headstart/utility.hpp>

namespace hs = headstart;
namespace hr = headstart::ranges;
namespace views = hs::views;
using hs::same_as;
using hs::detail::level;

namespace {
/// Three ranges of 1, 2 and so on have this combination at the place n, if the
/// last two are so long.
constexpr int combination(int n, int second, int third) {
  return 111 + n / (second * third) * 100 + n / third % second * 10 + n % third;
}
/// Whether a product of three such ranges shows all of them.
template <class Product>
constexpr bool shows(Product &&product, int first, int second, int third) {
  int n = 0;
  for (auto &&one : product) {
    if (digits_of_tuple(one) != combination(n, second, third)) {
      return false;
    }
    ++n;
  }
  return n == first * second * third;
}
} // namespace

CONSTEXPR_TEST(ranges, cartesian_product_shows_each_combination) {
  int one[] = {1, 2};
  int other[] = {3, 4};
  CHECK_EQ(digits_of_tuples(views::cartesian_product(one, other)), 13142324);
  CHECK_EQ(digits_of_tuples(views::cartesian_product(one)), 12);
  CHECK(shows(views::cartesian_product(views::iota(1, 4), views::iota(1, 3),
                                       views::iota(1, 5)),
              3, 2, 4));
  CHECK_EQ(views::cartesian_product(one, other, one).size(), 8U);
  CHECK_EQ(views::cartesian_product().size(), 1U);
  // This view has to look for its beginning, so it is no range if constant.
  auto late = one | views::drop_while([](int n) { return n < 2; });
  CHECK_EQ(views::cartesian_product(late, other).size(), 2U);
  static_assert(same_as<hr::range_value_t<decltype(views::cartesian_product())>,
                        hs::tuple<>>);
}

CONSTEXPR_TEST(ranges, cartesian_product_with_an_empty_range_is_empty) {
  int one[] = {1, 2};
  const auto none = views::empty<int>;
  const auto check = [](auto product) {
    CHECK(product.begin() == product.end() && product.empty());
    CHECK_EQ(product.size(), 0U);
    CHECK_EQ(product.end() - product.begin(), 0);
    CHECK(product.begin() + 0 == product.end());
  };
  check(views::cartesian_product(none, one));
  check(views::cartesian_product(one, none));
  check(views::cartesian_product(one, none, one));
  check(views::cartesian_product(one, one, none));
}

CONSTEXPR_TEST(ranges, cartesian_product_takes_ranges_of_each_kind) {
  int numbers[] = {1, 2, 3};
  kinds::each<level::input>([&](auto make) {
    const auto first = hr::subrange(make(numbers), make(numbers + 2));
    const auto open = views::counted(make(numbers), 2);
    CHECK(shows(views::cartesian_product(first, numbers, numbers), 2, 3, 3));
    CHECK(shows(views::cartesian_product(open, numbers, numbers), 2, 3, 3));
  });
  kinds::each<level::forward>([&](auto make) {
    const auto all = hr::subrange(make(numbers), make(numbers + 2));
    const auto open = views::counted(make(numbers), 2);
    CHECK(shows(views::cartesian_product(numbers, all, open), 3, 2, 2));
    CHECK(shows(views::cartesian_product(numbers, open, all), 3, 2, 2));
  });
}

CONSTEXPR_TEST(ranges, cartesian_product_goes_back) {
  int numbers[] = {1, 2, 3};
  kinds::each<level::bidirectional>([&](auto make) {
    const auto all = hr::subrange(make(numbers), make(numbers + 3));
    const auto two = hr::subrange(make(numbers), make(numbers + 2));
    const auto product = views::cartesian_product(two, all, two);
    auto it = product.end();
    for (int n = 12; n-- > 0;) {
      CHECK_EQ(digits_of_tuple(*--it), combination(n, 3, 2));
    }
    CHECK(it == product.begin());
  });
}

CONSTEXPR_TEST(ranges, cartesian_product_jumps) {
  int numbers[] = {1, 2, 3};
  const auto product =
      views::cartesian_product(views::iota(1, 3), numbers, views::iota(1, 3));
  CHECK_EQ(product.end() - product.begin(), 12);
  for (int from = 0; from <= 12; ++from) {
    for (int to = 0; to < 12; ++to) {
      auto it = product.begin() + from;
      CHECK_EQ(digits_of_tuple(it[to - from]), combination(to, 3, 2));
      it -= from - to;
      CHECK_EQ(it - (product.begin() + from), to - from);
      CHECK_EQ(it < product.begin() + from, to < from);
      CHECK_EQ(it == product.begin() + from, to == from);
    }
  }
}

// The second range has more elements than a distance can say. The steps in it
// must not go back in the first one.
CONSTEXPR_TEST(ranges, cartesian_product_jumps_in_a_long_row) {
  constexpr unsigned long long many = ~0ULL;
  constexpr long long far = hs::numeric_limits<long long>::max();
  const int table[] = {10, 20, 30};
  const auto all = views::cartesian_product(table, views::iota(0ULL, many));
  const auto is_at = [](auto at, int a, unsigned long long b) {
    return hs::get<0>(*at) == a && hs::get<1>(*at) == b;
  };
  const auto begin = all.begin();
  CHECK(is_at(begin + 1, 10, 1));
  CHECK(is_at(begin + 5 - 3, 10, 2));
  CHECK_EQ(hs::get<1>(all[7]), 7U);
  const auto middle = begin + far + 1;
  CHECK(is_at(middle, 10, 1ULL << 63U));
  const auto next = middle + far;
  CHECK(is_at(next, 20, 0));
  CHECK(is_at(next - 1, 10, many - 1));
  CHECK(is_at(next + 3 - 5, 10, many - 2));
  CHECK(is_at(next - 2 + 5, 20, 3));
  CHECK(next + 3 - far - far - 4 == begin);
}

/// The way through more than 2^63 combinations comes out below 0. It leads to
/// the same place, and never out of the first range.
CONSTEXPR_TEST(ranges, cartesian_product_goes_a_way_too_long_for_a_distance) {
  constexpr long long far = hs::numeric_limits<long long>::max();
  const int table[] = {10, 20, 30};
  const auto all =
      views::cartesian_product(table, views::iota(0ULL, (1ULL << 62U) + 1));
  const auto first = all.begin();
  const auto last = all.end();
  CHECK(first + (last - first) == last);
  CHECK(first - (first - last) == last);
  CHECK(last + (first - last) == first);
  CHECK(last - (last - first) == first);
  CHECK(last + far == last - far - 2);
  CHECK(first - far == first + far + 2);

  // Some views find a place this way.
  const auto two = views::zip(all, all);
  CHECK_EQ(hs::get<0>(hs::get<1>(two.back())), 30);
  const auto some = all | views::stride(1LL << 60U);
  CHECK_EQ(hs::get<0>(some[12]), 30);
  CHECK(some.end() - 13 == some.begin());
}

namespace {
constexpr char letters[65537] = {};
} // namespace
// On a system with 32 bits neither a size_t nor a pointer can count these.
CONSTEXPR_TEST(ranges, cartesian_product_counts_with_64_bits) {
  const auto pairs = views::cartesian_product(letters, letters);
  CHECK_EQ(pairs.size(), 65537ULL * 65537);
  CHECK_EQ(pairs.end() - pairs.begin(), 65537LL * 65537);
  CHECK_EQ(pairs.begin() - pairs.end(), -65537LL * 65537);
}

// 2^22 elements each. Modulo 2^64 they have no combination at all.
CONSTEXPR_TEST(ranges, cartesian_product_says_the_largest_number_for_more) {
  constexpr unsigned long long most = ~0ULL;
  constexpr int size = 1 << 22;
  const auto length = [](auto first, auto last) {
    return static_cast<unsigned long long>(last - first);
  };
  const auto some = views::iota(0, size);
  const auto all = views::cartesian_product(some, some, some);
  CHECK_EQ(all.size(), most);
  CHECK_EQ(length(all.begin(), all.end()), most);
  CHECK_EQ(length(all.begin(), hs::default_sentinel), most);
  CHECK_EQ(all.begin() - all.end(), 1);
  CHECK_EQ(all.begin() - hs::default_sentinel, 1);
  // Of 2^64 + 9 steps here, only the last row makes them too many.
  const auto two = views::cartesian_product(views::iota(0, 2),
                                            views::iota(0ULL, most / 2 + 6));
  CHECK_EQ(length(two.begin(), two.end() - 1), most);
  const auto none = views::empty<int>;
  CHECK_EQ(views::cartesian_product(some, some, some, none).size(), 0U);
}

// A distance of more than its type can say is right without a sign, as that of
// any other row is. So a step of this width finds 6 places.
CONSTEXPR_TEST(ranges, cartesian_product_is_as_long_as_a_row) {
  constexpr unsigned long long half = 1ULL << 63U;
  const auto wide = views::iota(0ULL, half / 2);
  const auto all = views::cartesian_product(views::iota(0, 3), wide);
  CHECK_EQ(all.size(), half / 2 * 3);
  CHECK_EQ(static_cast<unsigned long long>(all.end() - all.begin()),
           half / 2 * 3);
  CHECK_EQ(hs::ranges::distance(all | views::stride(1LL << 61U)), 6);
}

// The way from one row into the next one is short, however long the rows are.
CONSTEXPR_TEST(ranges, cartesian_product_measures_a_way_into_the_next_row) {
  constexpr long long far = hs::numeric_limits<long long>::max();
  const auto row = views::iota(0ULL, ~0ULL);
  const auto pairs = views::cartesian_product(row, row);
  const auto next = pairs.begin() + far + far + 1;
  CHECK_EQ(hs::get<0>(*next), 1U);
  CHECK_EQ((next + 3) - (next - 4), 7);
  CHECK_EQ((next - 4) - (next + 3), -7);
  CHECK_EQ(next - next, 0);
}

// These two ranges have 2^80 combinations, and a distance has only 64 bits.
CONSTEXPR_TEST(ranges, cartesian_product_has_an_order_of_far_places) {
  constexpr long long size = 1LL << 40U;
  const auto product =
      views::cartesian_product(views::iota(0LL, size), views::iota(0LL, size));
  const auto here = product.begin() + 5;
  auto there = here;
  for (int i = 0; i < 4; ++i) {
    there += 1LL << 62U;
  }
  CHECK(here < there);
  CHECK(!(there < here));
  // GCC 10 finds no <=> here, since it calls this iterator private.
#if HEADSTART_SPACESHIP && HEADSTART_GCC != 10
  CHECK((here <=> there) < 0);
  CHECK((there <=> here) > 0);
  CHECK((here <=> here) == 0);
  CHECK((here <=> here + 1) < 0);
#endif
}

CONSTEXPR_TEST(ranges, cartesian_product_can_be_without_an_end) {
  int numbers[] = {1, 2, 3};
  const auto product = views::cartesian_product(views::iota(1), numbers);
  auto it = product.begin() + 7;
  CHECK_EQ(digits_of_tuple(*it), 32);
  CHECK(it != product.end());
  static_assert(same_as<decltype(product.end()), hs::default_sentinel_t>);

  const kinds::maker<hs::forward_iterator_tag> make;
  const auto open =
      views::cartesian_product(views::counted(make(numbers), 2), numbers);
  CHECK_EQ(open.end() - open.begin(), 6);
  CHECK_EQ(open.begin() - open.end(), -6);
  CHECK_EQ(++open.begin() - open.end(), -5);
  CHECK_EQ(++open.begin() - open.begin(), 1);
}

CONSTEXPR_TEST(ranges, cartesian_product_gives_the_elements_themselves) {
  int one[] = {1, 2};
  int other[] = {3, 4};
  const auto product = views::cartesian_product(one, other);
  hr::iter_swap(product.begin(), product.begin() + 3);
  CHECK_EQ(digits(one), 21);
  CHECK_EQ(digits(other), 43);
  CHECK_EQ(digits_of_tuple(hr::iter_move(product.begin())), 24);
  for (auto [a, b] : product) {
    b += a;
  }
  CHECK_EQ(digits(other), 76);
}

CONSTEXPR_TEST(ranges, cartesian_product_can_be_constant) {
  auto one = views::cartesian_product(views::single(7), views::iota(1, 3));
  const auto &constant = one;
  decltype(constant.begin()) it;
  it = one.begin();
  CHECK(it == constant.begin() && it != constant.end());
  CHECK_EQ(digits_of_tuples(constant), 7172);
}

namespace {
template <class... R>
concept multiplies =
    requires(R... ranges) { views::cartesian_product(ranges...); };
template <class Tag> using walks = hr::subrange<kinds::walker<int, Tag>>;
using numbers = hr::subrange<int *>;
static_assert(multiplies<numbers, numbers> && !multiplies<numbers, int>);
static_assert(multiplies<walks<std::input_iterator_tag>, numbers>);
static_assert(!multiplies<numbers, walks<std::input_iterator_tag>>);
static_assert(
    same_as<hr::range_reference_t<hr::cartesian_product_view<numbers, numbers>>,
            hs::tuple<int &, int &>>);

using place = hr::iterator_t<hr::cartesian_product_view<numbers, numbers>>;
static_assert(noexcept(hr::iter_move(hs::declval<place &>())));
static_assert(noexcept(hr::iter_swap(hs::declval<place &>(),
                                     hs::declval<place &>())));

// All of these have 2^64 combinations or more. However far the places of the
// first range are, the way through them is never a short one.
CONSTEXPR_TEST(ranges, cartesian_product_is_long_with_far_places) {
  constexpr unsigned long long count = (1ULL << 63U) + 5;
  constexpr auto length = [](const auto &row) {
    const auto all = views::cartesian_product(row, views::iota(0, 2));
    return static_cast<unsigned long long>(all.end() - all.begin());
  };
  const auto many = views::iota(0ULL, count);
  CHECK_EQ(length(many), ~0ULL);
  CHECK_EQ(length(views::enumerate(many)), ~0ULL);
  CHECK_EQ(length(views::enumerate(many) | views::keys), ~0ULL);
  CHECK_EQ(length(views::repeat(1, count + 1) | views::drop(1)), ~0ULL);
}

#if HEADSTART_ASKS_STD && __cpp_lib_ranges_cartesian_product
template <class... It> consteval bool is_like_std() {
  return like_std::have_alike_parts<
      hr::cartesian_product_view<hr::subrange<It>...>,
      std::ranges::cartesian_product_view<std::ranges::subrange<It>...>>();
}
template <class Tag> using step = kinds::walker<int, Tag>;
static_assert(is_like_std<int *, int *>());
static_assert(is_like_std<step<std::forward_iterator_tag>, int *>());
static_assert(is_like_std<int *, step<std::forward_iterator_tag>>());
static_assert(is_like_std<step<std::bidirectional_iterator_tag>, int *>());
static_assert(is_like_std<int *, step<std::bidirectional_iterator_tag>>());
#endif
} // namespace

// What a function makes of the elements of several ranges.
// needs: c++20
#include "../../algorithms/kinds.hpp"
#include "digits.hpp"
#include "like_std.hpp"

#include <headstart/ranges.hpp>
#include <headstart/utility.hpp>

namespace hs = headstart;
namespace hr = headstart::ranges;
namespace views = hs::views;
using hs::same_as;
using hs::detail::level;

namespace {
struct sum {
  constexpr int operator()(int a, int b) const { return a + b; }
};
struct smaller {
  constexpr int &operator()(int &a, int &b) const { return b < a ? b : a; }
};
} // namespace

CONSTEXPR_TEST(ranges, zip_transform_calls_a_function_for_each_row) {
  int one[] = {1, 2, 3};
  const int other[] = {4, 5, 6, 7};
  CHECK_EQ(digits(views::zip_transform(sum(), one, other)), 579);
  CHECK_EQ(digits(views::zip_transform(sum(), other, one)), 579);
  CHECK_EQ(digits(views::zip_transform([](int n) { return n * 2; }, one)), 246);
  CHECK_EQ(digits(views::zip_transform(sum(), one, views::iota(0))), 135);
  CHECK_EQ(digits(views::zip_transform(sum(), one, views::empty<int>)), 0);
  CHECK(views::zip_transform([] { return 1; }).empty());
  CHECK_EQ(views::zip_transform(sum(), one, other).size(), 3U);
}

CONSTEXPR_TEST(ranges, zip_transform_takes_ranges_of_each_kind) {
  int one[] = {1, 2, 3};
  int other[] = {4, 5};
  kinds::each<level::input>([&](auto make) {
    const auto all = hr::subrange(make(one), make(one + 3));
    const auto open = views::counted(make(other), 2);
    CHECK_EQ(digits(views::zip_transform(sum(), all, other)), 57);
    CHECK_EQ(digits(views::zip_transform(sum(), all, all)), 246);
    CHECK_EQ(digits(views::zip_transform(sum(), open, all)), 57);
  });
  kinds::each<level::bidirectional>([&](auto make) {
    const auto all = hr::subrange(make(one), make(one + 3));
    const auto sums = views::zip_transform(sum(), all, all);
    auto it = sums.begin();
    ++it;
    CHECK_EQ(*++it, 6);
    CHECK_EQ(*--it, 4);
    CHECK_EQ(*it--, 4);
    CHECK(it == sums.begin());
  });
}

CONSTEXPR_TEST(ranges, zip_transform_jumps) {
  int one[] = {1, 2, 3};
  const int other[] = {4, 5, 6, 7};
  const auto sums = views::zip_transform(sum(), one, other);
  CHECK_EQ(digits(sums | views::reverse), 975);
  auto it = sums.end();
  it -= 2;
  CHECK_EQ(*it, 7);
  CHECK_EQ(it[1], 9);
  CHECK_EQ(it[-1], 5);
  CHECK_EQ(it - sums.begin(), 1);
  CHECK(sums.begin() < it && it < sums.end());
}

CONSTEXPR_TEST(ranges, zip_transform_gives_what_the_function_gives) {
  int one[] = {1, 5};
  int other[] = {4, 2};
  for (int &n : views::zip_transform(smaller(), one, other)) {
    n = 0;
  }
  CHECK_EQ(digits(one), 5);
  CHECK_EQ(digits(other), 40);
  // It asks each time, and not before.
  int asked = 0;
  auto count = [&asked](int n) {
    ++asked;
    return n;
  };
  auto numbers = views::zip_transform(count, one);
  auto it = numbers.begin();
  CHECK_EQ(asked, 0);
  CHECK_EQ(*it + *it, 0);
  CHECK_EQ(asked, 2);
}

CONSTEXPR_TEST(ranges, zip_transform_can_be_constant) {
  auto sums = views::zip_transform(sum(), views::single(7), views::iota(1));
  const auto &constant = sums;
  decltype(constant.begin()) it;
  it = sums.begin();
  CHECK(it == constant.begin() && it != constant.end() && it != sums.end());
  CHECK_EQ(digits(constant), 8);
}

namespace {
template <class F, class... R>
concept calls = requires(F function, R... ranges) {
  views::zip_transform(function, ranges...);
};
using numbers = hr::subrange<int *>;
static_assert(calls<sum, numbers, numbers> && !calls<sum, numbers>);
static_assert(!calls<sum> && !calls<sum, numbers, int>);
static_assert(
    !hr::borrowed_range<hr::zip_transform_view<sum, numbers, numbers>>);
static_assert(
    same_as<decltype(hr::zip_transform_view(sum(), numbers(), numbers())),
            hr::zip_transform_view<sum, numbers, numbers>>);

#if HEADSTART_ASKS_STD && HEADSTART_STD_MAKES_TUPLES && __cpp_lib_ranges_zip
template <class F, class... It> consteval bool is_like_std() {
  return like_std::are_alike<
      hr::zip_transform_view<F, hr::subrange<It>...>,
      std::ranges::zip_transform_view<F, std::ranges::subrange<It>...>>();
}
template <class Tag> using walks = kinds::walker<int, Tag>;
static_assert(is_like_std<sum, int *, int *>());
static_assert(is_like_std<smaller, int *, int *>());
static_assert(is_like_std<sum, int *, walks<std::input_iterator_tag>>());
static_assert(is_like_std<smaller, int *, walks<std::input_iterator_tag>>());
static_assert(is_like_std<sum, int *, walks<std::forward_iterator_tag>>());
static_assert(is_like_std<smaller, walks<std::forward_iterator_tag>, int *>());
static_assert(
    is_like_std<smaller, walks<std::bidirectional_iterator_tag>, int *>());
#endif
} // namespace

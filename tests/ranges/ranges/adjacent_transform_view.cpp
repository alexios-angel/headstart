// What a function makes of neighbors.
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
struct growth {
  constexpr int operator()(int a, int b) const { return b - a; }
};
struct first_of {
  constexpr int &operator()(int &a, int & /*b*/) const { return a; }
};
constexpr auto sum = [](auto... n) { return (0 + ... + n); };
} // namespace

CONSTEXPR_TEST(ranges, adjacent_transform_calls_a_function_for_neighbors) {
  int numbers[] = {1, 2, 4, 7};
  CHECK_EQ(digits(numbers | views::pairwise_transform(growth())), 123);
  CHECK_EQ(digits(views::pairwise_transform(numbers, growth())), 123);
  CHECK_EQ(digits(views::iota(1, 5) | views::adjacent_transform<3>(sum)), 69);
  CHECK_EQ(digits(numbers | views::adjacent_transform<1>(sum)), 1247);
  CHECK_EQ(digits(numbers | views::adjacent_transform<5>(sum)), 0);
  CHECK((numbers | views::adjacent_transform<0>(sum)).empty());
  CHECK_EQ((numbers | views::adjacent_transform<3>(sum)).size(), 2U);
  CHECK_EQ((numbers | views::adjacent_transform<5>(sum)).size(), 0U);
}

CONSTEXPR_TEST(ranges, adjacent_transform_takes_ranges_of_each_kind) {
  int numbers[] = {1, 2, 4, 7};
  constexpr int forwards[] = {0, 0, 1, 12, 123};
  constexpr int backwards[] = {0, 0, 1, 21, 321};
  kinds::each<level::forward>([&](auto make) {
    for (int size = 0; size < 5; ++size) {
      const auto all = hr::subrange(make(numbers), make(numbers + size));
      CHECK_EQ(digits(all | views::pairwise_transform(growth())),
               forwards[size]);
      const auto open = views::counted(make(numbers), size);
      CHECK_EQ(digits(open | views::pairwise_transform(growth())),
               forwards[size]);
    }
  });
  kinds::each<level::bidirectional>([&](auto make) {
    for (int size = 0; size < 5; ++size) {
      const auto all = hr::subrange(make(numbers), make(numbers + size));
      CHECK_EQ(digits_backwards(all | views::pairwise_transform(growth())),
               backwards[size]);
    }
  });
}

CONSTEXPR_TEST(ranges, adjacent_transform_jumps) {
  int numbers[] = {1, 2, 4, 7};
  const auto steps = numbers | views::pairwise_transform(growth());
  auto it = steps.end();
  CHECK_EQ(it - steps.begin(), 3);
  it -= 2;
  CHECK_EQ(*it, 2);
  CHECK_EQ(it[1], 3);
  CHECK_EQ(it[-1], 1);
  CHECK(steps.begin() < it && it < steps.end());
}

CONSTEXPR_TEST(ranges, adjacent_transform_gives_what_the_function_gives) {
  int numbers[] = {1, 2, 4};
  for (int &n : numbers | views::pairwise_transform(first_of())) {
    n += 5;
  }
  CHECK_EQ(digits(numbers), 674);
}

CONSTEXPR_TEST(ranges, adjacent_transform_can_be_constant) {
  auto one = views::single(7) | views::adjacent_transform<1>(sum);
  const auto &constant = one;
  decltype(constant.begin()) it;
  it = one.begin();
  CHECK(it == constant.begin() && it != constant.end());
  CHECK_EQ(digits(constant), 7);
  CHECK_EQ(*one.base().begin(), 7);
}

namespace {
template <class R, class F>
concept has_pairs = requires(R range, F function) {
  range | views::pairwise_transform(function);
};
using numbers = hr::subrange<int *>;
static_assert(has_pairs<numbers, growth> && !has_pairs<numbers, int>);
static_assert(!has_pairs<int, growth>);
static_assert(
    !has_pairs<hr::subrange<kinds::walker<int, std::input_iterator_tag>>,
               growth>);
static_assert(
    !hr::borrowed_range<hr::adjacent_transform_view<numbers, growth, 2>>);

#if HEADSTART_ASKS_STD && __cpp_lib_ranges_zip
template <class F, class It, class Last = It> consteval bool is_like_std() {
  return like_std::are_alike<
      hr::adjacent_transform_view<hr::subrange<It, Last>, F, 2>,
      std::ranges::adjacent_transform_view<std::ranges::subrange<It, Last>, F,
                                           2>>();
}
template <class Tag> using walks = kinds::walker<int, Tag>;
static_assert(is_like_std<growth, int *>());
static_assert(is_like_std<first_of, int *>());
static_assert(is_like_std<growth, walks<std::forward_iterator_tag>>());
static_assert(is_like_std<first_of, walks<std::forward_iterator_tag>>());
static_assert(is_like_std<first_of, walks<std::bidirectional_iterator_tag>>());
static_assert(is_like_std<growth, int *, std::unreachable_sentinel_t>());
#endif
} // namespace

// A range whose end has the type of its beginning.
// needs: c++20
#include "../../algorithms/kinds.hpp"
#include "like_std.hpp"

#include <headstart/ranges.hpp>
#include <headstart/span.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;
namespace views = hs::views;
using hs::detail::level;

namespace {
/// An algorithm from before C++20.
template <class It> constexpr auto sum_of(It first, It last) {
  typename hs::iterator_traits<It>::value_type sum = 0;
  for (; first != last; ++first) {
    sum += *first;
  }
  return sum;
}

CONSTEXPR_TEST(ranges, common_has_one_type_for_both_ends) {
  int numbers[] = {1, 2, 3, 4};
  kinds::each<level::forward>([&](auto make) {
    const auto start = make(numbers);
    const hs::ranges::subrange part(hs::counted_iterator(start, 3),
                                    hs::default_sentinel);
    auto all = part | views::common;
    static_assert(hs::ranges::common_range<decltype(all)>);
    CHECK_EQ(sum_of(all.begin(), all.end()), 6);
    CHECK_EQ(all.size(), 3U);
    const auto constant = views::common(part);
    CHECK_EQ(sum_of(constant.begin(), constant.end()), 6);
    CHECK_EQ(constant.size(), 3U);
    CHECK(constant.base().begin() == part.begin());
  });
}

CONSTEXPR_TEST(ranges, common_changes_only_what_it_has_to) {
  int numbers[] = {1, 2, 3, 4};
  auto same = numbers | views::common;
  static_assert(std::is_same_v<decltype(same), hs::ranges::ref_view<int[4]>>);
  CHECK(same.begin() == numbers);

  // An iterator that can jump finds the end by itself.
  const hs::ranges::subrange part(hs::counted_iterator(numbers + 0, 3),
                                  hs::default_sentinel);
  const auto all = part | views::common;
  static_assert(
      std::is_same_v<decltype(all.begin()), hs::counted_iterator<int *>>);
  CHECK_EQ(all.end() - all.begin(), 3);
  CHECK_EQ(all.back(), 3);
}

template <class R>
concept takes =
    requires(R &&range) { static_cast<R &&>(range) | views::common; };
static_assert(takes<int (&)[3]>);
static_assert(!takes<int>);
using counted_numbers =
    hs::ranges::subrange<hs::counted_iterator<int *>, hs::default_sentinel_t>;
static_assert(
    hs::ranges::borrowed_range<hs::ranges::common_view<counted_numbers>>);

#if HEADSTART_ASKS_STD
template <class R>
constexpr bool is_like_std =
    like_std::are_alike<decltype(hs::declval<R>() | views::common),
                        decltype(hs::declval<R>() | std::views::common)>();
template <class It>
using counted =
    hs::ranges::subrange<std::counted_iterator<It>, std::default_sentinel_t>;
static_assert(is_like_std<int (&)[4]>);
static_assert(is_like_std<counted<int *>>);
#endif
} // namespace

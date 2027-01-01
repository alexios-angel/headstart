// Each element together with the ones behind it.
// needs: c++20
#include "../../algorithms/kinds.hpp"
#include "digits.hpp"
#include "like_std.hpp"

#include <headstart/limits.hpp>
#include <headstart/ranges.hpp>
#include <headstart/tuple.hpp>
#include <headstart/utility.hpp>

namespace hs = headstart;
namespace hr = headstart::ranges;
namespace views = hs::views;
using hs::same_as;
using hs::detail::level;

CONSTEXPR_TEST(ranges, slide_shows_each_part_of_a_size) {
  int numbers[] = {1, 2, 3, 4};
  CHECK_EQ(digits_of_parts(numbers | views::slide(1)), 10203040);
  CHECK_EQ(digits_of_parts(numbers | views::slide(2)), 120230340);
  CHECK_EQ(digits_of_parts(views::slide(numbers, 3)), 12302340);
  CHECK_EQ(digits_of_parts(numbers | views::slide(4)), 12340);
  CHECK_EQ(digits_of_parts(numbers | views::slide(5)), 0);
  CHECK_EQ(digits_of_parts(views::empty<int> | views::slide(1)), 0);
  CHECK_EQ((numbers | views::slide(1)).size(), 4U);
  CHECK_EQ((numbers | views::slide(3)).size(), 2U);
  CHECK_EQ((numbers | views::slide(4)).size(), 1U);
  CHECK_EQ((numbers | views::slide(5)).size(), 0U);
  CHECK_EQ((numbers | views::slide(9)).size(), 0U);
}

namespace {
/// The numbers up to the last one, so many together, as digits_of_parts shows
/// them.
constexpr int together(int last, int width) {
  int all = 0;
  for (int first = 1; first + width - 1 <= last; ++first) {
    for (int n = first; n < first + width; ++n) {
      all = all * 10 + n;
    }
    all *= 10;
  }
  return all;
}
/// With an end of the same type as the beginning, and with another one.
template <class Make>
constexpr void slide(Make make, int *numbers, int size, int width) {
  const int wanted = together(size, width);
  const auto all = hr::subrange(make(numbers), make(numbers + size));
  CHECK_EQ(digits_of_parts(all | views::slide(width)), wanted);
  const auto counted = views::counted(make(numbers), size);
  CHECK_EQ(digits_of_parts(counted | views::slide(width)), wanted);
}
} // namespace

CONSTEXPR_TEST(ranges, slide_works_with_iterators_of_each_kind) {
  int numbers[] = {1, 2, 3, 4};
  kinds::each<level::forward>([&](auto make) {
    for (int both = 0; both < 25; ++both) {
      slide(make, numbers, both / 5, both % 5 + 1);
    }
  });
  kinds::each<level::bidirectional>([&](auto make) {
    auto parts = hr::subrange(make(numbers), make(numbers + 4)) //
                 | views::slide(2);
    auto it = parts.end();
    CHECK_EQ(digits(*--it), 34);
    CHECK_EQ(digits(*--it), 23);
    CHECK_EQ(digits(*it--), 23);
    CHECK(it == parts.begin());
  });
}

CONSTEXPR_TEST(ranges, slide_goes_on_for_ever) {
  auto parts = views::iota(1) | views::slide(3);
  auto it = parts.begin();
  it += 4;
  CHECK_EQ(digits(*it), 567);
  CHECK_EQ(digits(it[1]), 678);
  it -= 3;
  CHECK_EQ(digits(*it), 234);
  CHECK_EQ(digits(*--it), 123);
  CHECK(it == parts.begin() && it < it + 1 && it != parts.end());
  CHECK_EQ((it + 5) - it, 5);

  // An end of another type can still say how far it is.
  int numbers[] = {1, 2, 3, 4};
  auto counted =
      views::counted(kinds::maker<hs::bidirectional_iterator_tag>()(numbers),
                     4) |
      views::slide(3);
  CHECK_EQ(counted.end() - counted.begin(), 2);
  CHECK_EQ(counted.begin() - counted.end(), -2);
  auto second = ++counted.begin();
  CHECK_EQ(digits(*second), 234);
  CHECK_EQ(digits(*--second), 123);
}

CONSTEXPR_TEST(ranges, slide_jumps) {
  int numbers[] = {1, 2, 3, 4, 5};
  const auto parts = numbers | views::slide(2);
  CHECK_EQ(digits(parts[3]), 45);
  CHECK_EQ(parts.end() - parts.begin(), 4);
  auto it = parts.end();
  it -= 3;
  CHECK_EQ(digits(*it), 23);
  CHECK(parts.begin() < it && it < parts.end());
  CHECK_EQ(digits_of_parts(numbers | views::take(4) | views::slide(2) |
                           views::reverse),
           340230120);
  auto kept = numbers | views::slide(2);
  auto constant = hs::as_const(kept).begin();
  constant = kept.begin();
  CHECK(constant == hs::as_const(kept).begin());
  CHECK_EQ(digits(*constant), 12);
}

// A distance can't say how long these rows are. It comes out below 0.
CONSTEXPR_TEST(ranges, slide_finds_the_parts_of_a_long_row) {
  const auto pairs = views::iota(0ULL, ~0ULL) | views::slide(2);
  CHECK_EQ(pairs.size(), ~0ULL - 1);
  CHECK(!pairs.empty());
  CHECK_EQ(pairs.back()[1], ~0ULL - 1);
  constexpr long long most = hs::numeric_limits<long long>::max();
  const auto wide = views::iota(0ULL, 1ULL << 63U) | views::slide(most);
  CHECK_EQ(wide.size(), 2U);
  CHECK_EQ(wide.back()[0], 1U);

  // Here a step back from the beginning would leave the memory.
  const int table[] = {10, 20, 30};
  const auto all =
      views::cartesian_product(table, views::iota(0ULL, 1ULL << 62U));
  CHECK_EQ(hs::get<0>((all | views::slide(2)).back()[0]), 30);
}

CONSTEXPR_TEST(ranges, slide_looks_for_a_place_once) {
  int numbers[] = {1, 2, 3, 4, 5};
  int asked = 0;
  const auto any = [&asked](int) {
    ++asked;
    return true;
  };
  // Here it looks for its end from behind.
  auto parts = numbers | views::filter(any) | views::slide(3);
  CHECK_EQ(digits(*--parts.end()), 345);
  const int once = asked;
  CHECK(parts.end() == parts.end());
  CHECK_EQ(asked, once);
  // And here for the last element of the first part.
  asked = 0;
  auto open =
      views::counted(kinds::maker<hs::forward_iterator_tag>()(numbers), 5) |
      views::filter(any) | views::slide(3);
  CHECK(open.begin() != open.end());
  CHECK_EQ(asked, 3);
  CHECK(open.begin() == open.begin());
  CHECK_EQ(asked, 3);
}

namespace {
template <class R, class N>
concept slides = requires(R range, N n) { range | views::slide(n); };
static_assert(slides<hr::subrange<int *>, char>);
static_assert(!slides<hr::subrange<int *>, int *>);
static_assert(
    !slides<hr::subrange<kinds::walker<int, std::input_iterator_tag>>, int>);
static_assert(hr::borrowed_range<hr::slide_view<hr::subrange<int *>>>);
static_assert(!hr::borrowed_range<hr::slide_view<hr::single_view<int>>>);

#if HEADSTART_ASKS_STD && __cpp_lib_ranges_slide
template <class It, class Last = It> consteval bool is_like_std() {
  return like_std::have_alike_parts<
      hr::slide_view<hr::subrange<It, Last>>,
      std::ranges::slide_view<std::ranges::subrange<It, Last>>>();
}
static_assert(is_like_std<int *>());
static_assert(is_like_std<kinds::walker<int, std::forward_iterator_tag>>());
static_assert(
    is_like_std<kinds::walker<int, std::bidirectional_iterator_tag>>());
static_assert(is_like_std<int *, std::unreachable_sentinel_t>());
#endif
} // namespace

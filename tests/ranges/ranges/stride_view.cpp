// Every second element, or every third.
// needs: c++20
#include "../../algorithms/kinds.hpp"
#include "digits.hpp"
#include "like_std.hpp"

#include <headstart/limits.hpp>
#include <headstart/ranges.hpp>
#include <headstart/utility.hpp>

namespace hs = headstart;
namespace hr = headstart::ranges;
namespace views = hs::views;
using hs::same_as;
using hs::detail::level;

namespace {
/// Each so many of the numbers up to the last one.
constexpr int every(int width, int last) {
  int all = 0;
  for (int n = 1; n <= last; n += width) {
    all = all * 10 + n;
  }
  return all;
}
constexpr int turned(int all) {
  int result = 0;
  for (; all != 0; all /= 10) {
    result = result * 10 + all % 10;
  }
  return result;
}
} // namespace

CONSTEXPR_TEST(ranges, stride_leaves_out_what_is_between) {
  int numbers[] = {1, 2, 3, 4, 5, 6, 7};
  CHECK_EQ(digits(numbers | views::stride(1)), 1234567);
  CHECK_EQ(digits(numbers | views::stride(2)), 1357);
  CHECK_EQ(digits(numbers | views::stride(3)), 147);
  CHECK_EQ(digits(views::stride(numbers, 4)), 15);
  CHECK_EQ(digits(numbers | views::stride(7)), 1);
  CHECK_EQ(digits(numbers | views::stride(100)), 1);
  CHECK_EQ(digits(views::empty<int> | views::stride(2)), 0);
  CHECK_EQ((numbers | views::stride(3)).size(), 3U);
  CHECK_EQ((numbers | views::take(6) | views::stride(3)).size(), 2U);
  CHECK_EQ((numbers | views::stride(100)).size(), 1U);
  CHECK_EQ((numbers | views::stride(3)).stride(), 3);
}

CONSTEXPR_TEST(ranges, stride_works_with_iterators_of_each_kind) {
  int numbers[] = {1, 2, 3, 4, 5, 6, 7};
  kinds::each<level::input>([&](auto make) {
    for (int size = 0; size <= 7; ++size) {
      const auto all = hr::subrange(make(numbers), make(numbers + size));
      CHECK_EQ(digits(all | views::stride(3)), every(3, size));
    }
  });
  kinds::each<level::bidirectional>([&](auto make) {
    const auto all = hr::subrange(make(numbers), make(numbers + 7));
    for (int width = 1; width < 9; ++width) {
      CHECK_EQ(digits_backwards(all | views::stride(width)),
               turned(every(width, 7)));
    }
  });
}

CONSTEXPR_TEST(ranges, stride_jumps) {
  int numbers[] = {1, 2, 3, 4, 5, 6, 7, 8};
  const auto some = numbers | views::stride(3); // 1, 4 and 7
  CHECK_EQ(some[2], 7);
  CHECK_EQ(some.end() - some.begin(), 3);
  CHECK_EQ(some.begin() - some.end(), -3);
  auto it = some.end();
  it -= 1;
  CHECK_EQ(*it, 7);
  it += 1;
  CHECK(it == some.end());
  it += -2;
  CHECK_EQ(*it, 4);
  it += 0;
  CHECK_EQ(*it, 4);
  CHECK(some.begin() < it && it < some.end());
  CHECK(it.base() == numbers + 3);
  CHECK_EQ(digits(some | views::reverse), 741);
  CHECK_EQ((some.begin() + 3) - some.end(), 0);

  // The end may be another type, and still say how far it is.
  const auto counted =
      views::counted(kinds::maker<hs::bidirectional_iterator_tag>()(numbers),
                     8) |
      views::stride(3);
  CHECK_EQ(counted.end() - counted.begin(), 3);
  CHECK_EQ(counted.begin() - counted.end(), -3);

  auto kept = numbers | views::stride(2);
  auto constant = hs::as_const(kept).begin();
  constant = kept.begin();
  CHECK(constant == hs::as_const(kept).begin());
  hr::iter_swap(kept.begin(), kept.begin() + 1);
  CHECK_EQ(numbers[0], 3);
  static_assert(same_as<decltype(hr::iter_move(kept.begin())), int &&>);
}

/// A row can have more numbers than a distance can say, and only a few steps.
CONSTEXPR_TEST(ranges, stride_counts_wide_steps_over_a_long_row) {
  const auto check = [](auto numbers, int count) {
    const auto some = numbers | views::stride(1LL << 60);
    int seen = 0;
    for (auto n : some) {
      CHECK(n == some[seen]);
      ++seen;
    }
    CHECK_EQ(seen, count);
    CHECK_EQ(some.size(), static_cast<unsigned>(count));
    CHECK_EQ(some.end() - some.begin(), count);
    CHECK_EQ(some.begin() - some.end(), -count);
    CHECK(some.begin() + count == some.end());
    CHECK(some.end() - count == some.begin());
    CHECK(*--some.end() == some[count - 1]);
  };
  constexpr auto largest = hs::numeric_limits<long long>::max();
  check(views::iota(0ULL, ~0ULL), 16);
  check(views::iota(0ULL, ~0ULL) | views::reverse, 16);
  check(views::iota(-largest, largest), 16);
  check(views::iota(0LL, largest), 8);

  // Nor can a distance say how many these are. It still leads to the other end.
  const auto check_ends = [](auto numbers) {
    const auto each = numbers | views::stride(1);
    CHECK(each.begin() + (each.end() - each.begin()) == each.end());
    CHECK(each.end() - (each.end() - each.begin()) == each.begin());
    CHECK(each.end() + (each.begin() - each.end()) == each.begin());
  };
  check_ends(views::iota(-largest - 1, 0LL));
  check_ends(views::iota(0ULL, ~0ULL));
}

namespace {
template <class R, class N>
concept strides = requires(R range, N n) { range | views::stride(n); };
static_assert(strides<hr::subrange<int *>, char>);
static_assert(!strides<hr::subrange<int *>, int *>);
static_assert(hr::borrowed_range<hr::stride_view<hr::subrange<int *>>>);

#if HEADSTART_ASKS_STD && __cpp_lib_ranges_stride
template <class It> consteval bool is_like_std() {
  return like_std::are_alike<
      hr::stride_view<hr::subrange<It>>,
      std::ranges::stride_view<std::ranges::subrange<It>>>();
}
static_assert(is_like_std<int *>());
static_assert(is_like_std<kinds::walker<int, std::forward_iterator_tag>>());
static_assert(
    is_like_std<kinds::walker<int, std::bidirectional_iterator_tag>>());
static_assert(is_like_std<kinds::walker<int, std::input_iterator_tag>>());
#endif
} // namespace

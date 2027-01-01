// Parts with so many elements each.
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

CONSTEXPR_TEST(ranges, chunk_cuts_after_so_many) {
  int numbers[] = {1, 2, 3, 4, 5, 6, 7};
  CHECK_EQ(digits_of_parts(numbers | views::chunk(3)), 1230456070);
  CHECK_EQ(digits_of_parts(views::chunk(numbers, 4)), 123405670);
  CHECK_EQ(digits_of_parts(numbers | views::chunk(7)), 12345670);
  CHECK_EQ(digits_of_parts(numbers | views::chunk(100)), 12345670);
  CHECK_EQ(digits_of_parts(numbers | views::take(4) | views::chunk(1)),
           10203040);
  CHECK_EQ(digits_of_parts(views::empty<int> | views::chunk(2)), 0);
  CHECK_EQ((numbers | views::chunk(3)).size(), 3U);
  CHECK_EQ((numbers | views::take(6) | views::chunk(3)).size(), 2U);
  CHECK_EQ((numbers | views::chunk(100)).size(), 1U);
}

namespace {
/// The numbers up to the last one in parts, as digits_of_parts shows them.
constexpr int in_parts(int last, int width) {
  int all = 0;
  for (int n = 1; n <= last; ++n) {
    all = all * 10 + n;
    all *= n % width == 0 || n == last ? 10 : 1;
  }
  return all;
}
/// With an end of the same type as the beginning, and with another one.
template <class Make>
constexpr void cut(Make make, int *numbers, int size, int width) {
  const auto all = hr::subrange(make(numbers), make(numbers + size));
  CHECK_EQ(digits_of_parts(all | views::chunk(width)), in_parts(size, width));
  auto counted = views::counted(make(numbers), size) | views::chunk(width);
  CHECK_EQ(digits_of_parts(counted), in_parts(size, width));
  CHECK_EQ(int(counted.size()), (size + width - 1) / width);
}
} // namespace

CONSTEXPR_TEST(ranges, chunk_works_with_iterators_of_each_kind) {
  int numbers[] = {1, 2, 3, 4, 5};
  kinds::each<level::input>([&](auto make) {
    for (int both = 0; both < 36; ++both) {
      cut(make, numbers, both / 6, both % 6 + 1);
    }
  });
  kinds::each<level::bidirectional>([&](auto make) {
    const auto all = hr::subrange(make(numbers), make(numbers + 5));
    auto parts = all | views::chunk(2);
    auto it = hr::next(parts.begin(), parts.end());
    CHECK_EQ(digits(*--it), 5);
    CHECK_EQ(digits(*--it), 34);
    CHECK_EQ(digits(*--it), 12);
    CHECK(it == parts.begin() && it.base() == all.begin());
  });
}

CONSTEXPR_TEST(ranges, chunk_reads_a_range_once) {
  int numbers[] = {1, 2, 3, 4, 5, 6, 7};
  const kinds::maker<hs::input_iterator_tag> make{};
  auto parts = views::counted(make(numbers), 7) | views::chunk(3);
  static_assert(!hr::forward_range<decltype(parts)>);
  static_assert(!hs::copyable<hr::iterator_t<decltype(parts)>>);
  auto it = parts.begin();
  CHECK_EQ(parts.end() - it, 3);
  CHECK_EQ(it - parts.end(), -3);
  auto part = *it;
  CHECK_EQ(part.size(), 3U);
  auto at = part.begin();
  CHECK_EQ(*at, 1);
  ++at;
  static_assert(!hs::copyable<decltype(at)>);
  // What nobody has read of a part is left out.
  CHECK_EQ(part.end() - at, 2);
  CHECK_EQ(at - part.end(), -2);
  CHECK_EQ(parts.end() - it, 3);
  CHECK_EQ(digits(*++it), 456);
  // At the end of a part the iterator of the view is still in it.
  CHECK_EQ(parts.end() - it, 2);
  CHECK(it != parts.end());
  CHECK_EQ(digits(*++it), 7);
  CHECK(it != parts.end());
  CHECK_EQ(parts.end() - it, 1);
  CHECK(++it == parts.end());
  CHECK_EQ(parts.end() - it, 0);
}

CONSTEXPR_TEST(ranges, a_part_that_is_read_once_can_change) {
  int numbers[] = {1, 2, 3};
  const kinds::maker<hs::input_iterator_tag> make{};
  auto parts = hr::subrange(make(numbers), make(numbers + 3)) //
               | views::chunk(2);
  auto it = parts.begin();
  auto at = (*it).begin();
  static_assert(same_as<decltype(*at), int &>);
  static_assert(same_as<decltype(hr::iter_move(at)), int &&>);
  CHECK(at.base() == make(numbers));
  hr::iter_swap(at, (*it).begin());
  *at = 5;
  CHECK_EQ(numbers[0], 5);
}

CONSTEXPR_TEST(ranges, chunk_jumps) {
  int numbers[] = {1, 2, 3, 4, 5, 6, 7, 8};
  const auto parts = numbers | views::chunk(3);
  CHECK_EQ(digits(parts[1]), 456);
  CHECK_EQ(digits(parts[2]), 78);
  CHECK_EQ(parts.end() - parts.begin(), 3);
  auto it = parts.end();
  it -= 1;
  CHECK_EQ(digits(*it), 78);
  CHECK(++it == parts.end());
  it -= 2;
  CHECK_EQ(digits(it[0]), 456);
  CHECK(parts.begin() < it && it < parts.end());
  CHECK_EQ(digits_of_parts(numbers | views::take(5) | views::chunk(2) |
                           views::reverse),
           50340120);
  auto kept = numbers | views::chunk(2);
  auto constant = hs::as_const(kept).begin();
  constant = kept.begin();
  CHECK(constant == hs::as_const(kept).begin());
}

CONSTEXPR_TEST(ranges, chunk_cuts_a_row_longer_than_a_distance) {
  const auto parts = views::iota(0ULL, ~0ULL) | views::chunk(1LL << 60);
  CHECK_EQ(parts.size(), 16U);
  CHECK_EQ(parts.end() - parts.begin(), 16);
  CHECK_EQ(parts.back().front(), 15ULL << 60);
  CHECK_EQ(parts.back().size(), (1ULL << 60) - 1);
}

namespace {
template <class R, class N>
concept chunks = requires(R range, N n) { range | views::chunk(n); };
static_assert(chunks<hr::subrange<int *>, char>);
static_assert(!chunks<hr::subrange<int *>, int *>);
static_assert(hr::borrowed_range<hr::chunk_view<hr::subrange<int *>>>);
static_assert(!hr::borrowed_range<hr::chunk_view<hr::single_view<int>>>);
using once = kinds::walker<int, std::input_iterator_tag>;
static_assert(!hr::borrowed_range<hr::chunk_view<hr::subrange<once>>>);

#if HEADSTART_ASKS_STD && __cpp_lib_ranges_chunk
template <class It> consteval bool is_like_std() {
  return like_std::have_alike_parts<
      hr::chunk_view<hr::subrange<It>>,
      std::ranges::chunk_view<std::ranges::subrange<It>>>();
}
static_assert(is_like_std<int *>());
static_assert(is_like_std<once>());
static_assert(is_like_std<kinds::walker<int, std::forward_iterator_tag>>());
static_assert(
    is_like_std<kinds::walker<int, std::bidirectional_iterator_tag>>());
#endif
} // namespace

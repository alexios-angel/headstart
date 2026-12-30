// Neighbors that belong together.
// needs: c++20
#include "../../algorithms/kinds.hpp"
#include "digits.hpp"
#include "like_std.hpp"

#include <headstart/functional.hpp>
#include <headstart/ranges.hpp>
#include <headstart/utility.hpp>

namespace hs = headstart;
namespace hr = headstart::ranges;
namespace views = hs::views;
using hs::same_as;
using hs::detail::level;

namespace {
constexpr auto goes_up = [](int a, int b) { return a <= b; };
struct point {
  int x;
  constexpr bool is_beside(const point &other) const {
    return x + 1 == other.x;
  }
};
} // namespace

CONSTEXPR_TEST(ranges, chunk_by_cuts_between_strangers) {
  int numbers[] = {1, 2, 2, 1, 3, 2};
  CHECK_EQ(digits_of_parts(numbers | views::chunk_by(goes_up)), 122013020);
  CHECK_EQ(digits_of_parts(
               views::chunk_by(numbers | views::take(4), hs::equal_to<>())),
           1022010);
  CHECK_EQ(
      digits_of_parts(numbers | views::chunk_by([](int, int) { return true; })),
      1221320);
  CHECK_EQ(digits_of_parts(numbers | views::take(3) |
                           views::chunk_by([](int, int) { return false; })),
           102020);
  CHECK_EQ(digits_of_parts(views::empty<int> | views::chunk_by(goes_up)), 0);
  CHECK_EQ(digits_of_parts(views::single(4) | views::chunk_by(goes_up)), 40);

  const point points[] = {{1}, {2}, {4}};
  auto runs = points | views::chunk_by(&point::is_beside);
  CHECK_EQ(hr::distance(runs), 2);
  CHECK_EQ((*runs.begin()).size(), 2U);
}

CONSTEXPR_TEST(ranges, chunk_by_goes_back) {
  int numbers[] = {1, 2, 2, 1, 3, 2};
  kinds::each<level::bidirectional>([&](auto make) {
    auto parts = hr::subrange(make(numbers), make(numbers + 6)) |
                 views::chunk_by(goes_up);
    CHECK_EQ(digits_of_parts(parts), 122013020);
    auto it = parts.end();
    CHECK_EQ((*--it).front(), 2);
    CHECK_EQ(hr::distance(*--it), 2);
    CHECK_EQ((*it).front(), 1);
    CHECK_EQ(hr::distance(*--it), 3);
    CHECK(it == parts.begin());
    CHECK_EQ(digits_of_parts(parts | views::reverse), 201301220);
  });
  kinds::each<level::forward>([&](auto make) {
    auto parts = views::counted(make(numbers), 6) | views::chunk_by(goes_up);
    CHECK_EQ(digits_of_parts(parts), 122013020);
    auto it = parts.begin();
    const auto first = it++;
    CHECK(first == parts.begin() && it != first && it != parts.end());
    CHECK_EQ(parts.pred()(1, 2), true);
  });
}

CONSTEXPR_TEST(ranges, chunk_by_looks_for_the_first_end_once) {
  int numbers[] = {1, 2, 2, 1, 3, 2};
  int asked = 0;
  auto parts = numbers | views::chunk_by([&asked](int a, int b) {
                 ++asked;
                 return a <= b;
               });
  CHECK_EQ((*parts.begin()).size(), 3U);
  CHECK_EQ(asked, 3);
  CHECK_EQ((*parts.begin()).size(), 3U);
  CHECK_EQ(asked, 3);
}

namespace {
#if HEADSTART_ASKS_STD && __cpp_lib_ranges_chunk_by
template <class It> consteval bool is_like_std() {
  using order = decltype(goes_up);
  return like_std::have_alike_parts<
      hr::chunk_by_view<hr::subrange<It>, order>,
      std::ranges::chunk_by_view<std::ranges::subrange<It>, order>>();
}
static_assert(is_like_std<int *>());
static_assert(is_like_std<kinds::walker<int, std::forward_iterator_tag>>());
#endif
} // namespace

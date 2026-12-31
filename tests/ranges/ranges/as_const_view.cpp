// The same elements, but only to read them.
// needs: c++20
#include "../../algorithms/kinds.hpp"
#include "like_std.hpp"

#include <headstart/array.hpp>
#include <headstart/ranges.hpp>
#include <headstart/span.hpp>
#include <headstart/string_view.hpp>
#include <headstart/utility.hpp>

#include <array>

namespace hs = headstart;
namespace hr = headstart::ranges;
namespace views = hs::views;
using hs::same_as;
using hs::detail::level;

namespace {
constexpr auto is_odd = [](int n) { return n % 2 != 0; };
constexpr auto half = [](int n) { return n / 2; };
/// What views::as_const makes of a range.
template <class R> using seen = decltype(hs::declval<R>() | views::as_const);

CONSTEXPR_TEST(ranges, as_const_takes_the_shortest_way) {
  using numbers = hs::array<int, 3>;
  // A container that somebody else keeps is looked at as const.
  static_assert(same_as<seen<numbers &>, hr::ref_view<const numbers>>);
  static_assert(same_as<seen<const numbers &>, hr::ref_view<const numbers>>);
  static_assert(same_as<seen<int (&)[3]>, hr::ref_view<const int[3]>>);
  static_assert(
      same_as<seen<hr::ref_view<numbers>>, hr::ref_view<const numbers>>);
  // These know their own constant type.
  static_assert(same_as<seen<hs::span<int>>, hs::span<const int>>);
  static_assert(same_as<seen<hs::span<int, 3> &>, hs::span<const int, 3>>);
  static_assert(same_as<seen<hr::empty_view<int>>, hr::empty_view<const int>>);
  // Nothing can be changed here to begin with.
  static_assert(same_as<seen<hs::string_view>, hs::string_view>);
  static_assert(same_as<seen<hs::span<const int>>, hs::span<const int>>);
  using halves = decltype(hs::declval<numbers &>() | views::transform(half));
  static_assert(same_as<seen<halves>, halves>);
  // The rest gets a view around it.
  static_assert(
      same_as<seen<numbers>, hr::as_const_view<hr::owning_view<numbers>>>);
  using odd = decltype(hs::declval<numbers &>() | views::filter(is_odd));
  static_assert(same_as<seen<odd>, hr::as_const_view<odd>>);
  static_assert(
      same_as<seen<hr::ref_view<odd>>, hr::as_const_view<hr::ref_view<odd>>>);

  numbers all = {1, 2, 3};
  CHECK(&*(all | views::as_const).begin() == all.data());
  CHECK_EQ((hs::span<int>(all) | views::as_const).size(), 3U);
  CHECK((hs::span<int>(all) | views::as_const).data() == all.data());
  CHECK((views::empty<int> | views::as_const).empty());
}

CONSTEXPR_TEST(ranges, as_const_shows_all_elements) {
  int numbers[] = {1, 2, 3, 4, 5};
  auto odd = numbers | views::filter(is_odd) | views::as_const;
  static_assert(same_as<decltype(*odd.begin()), const int &>);
  static_assert(same_as<decltype(odd.front()), const int &>);
  int sum = 0;
  for (const int &n : odd) {
    sum = sum * 10 + n;
  }
  CHECK_EQ(sum, 135);
  CHECK(odd.begin().base().base() == numbers);
  CHECK_EQ(odd.back(), 5);
  CHECK_EQ(*(odd | views::reverse).begin(), 5);

  auto kept = views::as_const(hs::array<int, 3>{4, 5, 6});
  static_assert(same_as<decltype(kept[1]), const int &>);
  CHECK_EQ(kept[1], 5);
  CHECK_EQ(kept.size(), 3U);
  CHECK_EQ(hs::as_const(kept).size(), 3U);
  CHECK_EQ(kept.end() - kept.begin(), 3);
  CHECK_EQ(*hs::as_const(kept).begin(), 4);
  static_assert(hr::contiguous_range<decltype(kept)>);
  CHECK(kept.data() == &kept.front());
  auto back = hs::move(kept) | views::take(2) | views::reverse;
  CHECK_EQ(back[0], 5);
  CHECK(back.begin() < back.end());
}

CONSTEXPR_TEST(ranges, as_const_works_with_iterators_of_each_kind) {
  int numbers[] = {1, 2, 3};
  kinds::each<level::input>([&](auto make) {
    auto all = hr::subrange(make(numbers), make(numbers + 3));
    auto read = all | views::as_const;
    static_assert(same_as<hr::range_reference_t<decltype(read)>, const int &>);
    static_assert(hr::constant_range<decltype(read)>);
    static_assert(hr::constant_range<const decltype(read)>);
    static_assert(hr::common_range<decltype(read)>);
    static_assert(hr::common_range<const decltype(read)>);
    static_assert(hr::view<decltype(read)>);
    static_assert(hr::borrowed_range<decltype(read)>);
    int sum = 0;
    for (const int &n : read) {
      sum = sum * 10 + n;
    }
    CHECK_EQ(sum, 123);
  });
}

CONSTEXPR_TEST(ranges, every_view_has_cbegin_and_cend) {
  int numbers[] = {1, 2, 3};
  auto two = numbers | views::take(2);
  static_assert(same_as<decltype(*two.begin()), int &>);
  static_assert(same_as<decltype(*two.cbegin()), const int &>);
  static_assert(same_as<decltype(two.cbegin()), decltype(two.cend())>);
  CHECK_EQ(two.cend() - two.cbegin(), 2);
  CHECK_EQ(*hs::as_const(two).cbegin(), 1);
  static_assert(same_as<decltype(hs::as_const(two).cbegin()),
                        decltype(hs::as_const(two).cend())>);
  CHECK(hs::as_const(two).cend() == two.cend());

  auto odd = numbers | views::filter(is_odd);
  static_assert(same_as<decltype(*odd.cbegin()), const int &>);
  CHECK_EQ(*odd.cbegin(), 1);
  CHECK(odd.cend() == odd.end());
}

#if HEADSTART_ASKS_STD && __cpp_lib_ranges_as_const
template <class R>
using seen_by_std = decltype(std::views::as_const(std::declval<R>()));
/// Whether both libraries choose the same kind of view for a range of theirs.
static_assert(
    std::is_same_v<
        std::ranges::range_reference_t<seen<std::array<int, 3> &>>,
        std::ranges::range_reference_t<seen_by_std<std::array<int, 3> &>>>);
#endif
} // namespace

// A whole range as a view.
// needs: c++20
#include "../../algorithms/kinds.hpp"

#include <headstart/ranges.hpp>
#include <headstart/span.hpp>
#include <headstart/string_view.hpp>
#include <headstart/vector.hpp>

#include <initializer_list>
#include <iterator>

namespace hs = headstart;
namespace views = hs::views;
using hs::detail::level;

namespace {
using numbers_type = hs::vector<int>;
template <class R> using all_of = views::all_t<R>;
template <class A, class B> constexpr bool same = hs::is_same_v<A, B>;
static_assert(same<all_of<int (&)[3]>, hs::ranges::ref_view<int[3]>>);
static_assert(same<all_of<const numbers_type &>,
                   hs::ranges::ref_view<const numbers_type>>);
static_assert(
    same<all_of<numbers_type>, hs::ranges::owning_view<numbers_type>>);
static_assert(same<all_of<hs::string_view>, hs::string_view>);
static_assert(same<all_of<const hs::string_view &>, hs::string_view>);
static_assert(same<all_of<hs::span<int, 3>>, hs::span<int, 3>>);
static_assert(hs::ranges::borrowed_range<hs::string_view>);
static_assert(hs::ranges::borrowed_range<hs::span<const int>>);
template <class R>
concept has_all = requires(R &&range) { views::all(static_cast<R &&>(range)); };
static_assert(!has_all<int>);
static_assert(!has_all<int (&&)[3]>);
static_assert(!has_all<const numbers_type>);
static_assert(!has_all<std::initializer_list<int>>);
static_assert(has_all<std::initializer_list<int> &>);

using ref = hs::ranges::ref_view<const numbers_type>;
static_assert(hs::is_convertible_v<numbers_type &, ref>);
static_assert(!hs::is_constructible_v<ref, numbers_type>);
static_assert(!hs::is_constructible_v<ref, const numbers_type>);
static_assert(hs::ranges::borrowed_range<ref> && hs::ranges::view<ref>);
static_assert(sizeof(ref) == sizeof(int *));
using owner = hs::ranges::owning_view<numbers_type>;
static_assert(hs::ranges::view<owner> && !hs::copyable<owner>);
static_assert(!hs::ranges::borrowed_range<owner>);
static_assert(hs::ranges::borrowed_range<
              hs::ranges::owning_view<hs::ranges::subrange<int *>>>);
static_assert(noexcept(views::all(hs::declval<numbers_type &>())));
static_assert(noexcept(views::all(hs::declval<numbers_type>())));

CONSTEXPR_20_TEST(ranges, ref_view_looks_at_a_range) {
  numbers_type numbers{1, 2, 3};
  auto view = views::all(numbers);
  CHECK_EQ(&view.base(), &numbers);
  CHECK_EQ(view.size(), 3U);
  CHECK_EQ(view.data(), numbers.data());
  CHECK(!view.empty());
  view.front() = 7;
  CHECK_EQ(numbers[0], 7);
  numbers.clear();
  CHECK(view.empty());
  numbers_type others{4};
  view = others;
  CHECK_EQ(view.back(), 4);
}

CONSTEXPR_20_TEST(ranges, owning_view_keeps_a_range) {
  auto view = numbers_type{1, 2, 3} | views::all;
  CHECK_EQ(view.size(), 3U);
  view[1] = 5;
  const auto &constant = view;
  CHECK_EQ(constant[1], 5);
  CHECK_EQ(constant.end() - constant.begin(), 3);
  CHECK_EQ(constant.data(), view.base().data());
  auto other = static_cast<owner &&>(view);
  CHECK_EQ(other.back(), 3);
  view = static_cast<owner &&>(other);
  const numbers_type taken = static_cast<owner &&>(view).base();
  CHECK_EQ(taken.size(), 3U);
  CHECK(owner().empty());
  static_assert(
      same<decltype(hs::declval<const owner>().base()), const numbers_type &&>);
}
} // namespace

// What a function gives for each element.
// needs: c++20
#include "../../algorithms/kinds.hpp"

#include <headstart/ranges.hpp>
#include <headstart/vector.hpp>

#include <compare>
#include <iterator>
#include <type_traits>
#if _GLIBCXX_RELEASE >= 14 && !(defined(__clang__) && __clang_major__ < 17)
#include <ranges>
#define HEADSTART_ASKS_STD 1
#endif

namespace hs = headstart;
namespace views = hs::views;
using hs::detail::level;

namespace {
constexpr auto twice = [](int n) { return 2 * n; };
/// An end of another type than the iterators, which knows how far it is away.
struct at_place {
  int *last = nullptr;
  template <class Tag>
  friend constexpr bool operator==(const kinds::walker<int, Tag> &it,
                                   at_place end) {
    return it.place == end.last;
  }
  template <class Tag>
  friend constexpr hs::ptrdiff_t operator-(const kinds::walker<int, Tag> &it,
                                           at_place end) {
    return it.place - end.last;
  }
  template <class Tag>
  friend constexpr hs::ptrdiff_t operator-(at_place end,
                                           const kinds::walker<int, Tag> &it) {
    return end.last - it.place;
  }
};

CONSTEXPR_TEST(ranges, transform_calls_the_function) {
  int numbers[] = {1, 2, 3, 4};
  kinds::each<level::input>([&](auto make) {
    hs::ranges::subrange part(make(numbers), make(numbers + 4));
    int sum = 0;
    for (int n : part | views::transform(twice)) {
      sum = 10 * sum + n;
    }
    CHECK_EQ(sum, 2468);
  });
}

template <class It>
constexpr void jumps(It first, It last, const int *numbers) {
  CHECK_EQ(last - first, 4);
  CHECK_EQ(first[2], 6);
  CHECK_EQ(*(first + 1), 4);
  CHECK_EQ(*(1 + first), 4);
  CHECK_EQ(*(last - 1), 8);
  It it = first;
  it += 3;
  CHECK_EQ(*it, 8);
  it -= 2;
  CHECK_EQ(*it, 4);
  CHECK_EQ(*it++, 4);
  CHECK_EQ(*it--, 6);
  CHECK_EQ(kinds::place(it.base()), numbers + 1);
  CHECK(first < it && it > first && first <= it && it >= first);
  CHECK(!(it < first) && !(first > it) && !(it <= first) && !(first >= it));
  CHECK(first <= first && first >= first && first != it);
}
CONSTEXPR_TEST(ranges, transform_jumps) {
  int numbers[] = {1, 2, 3, 4};
  kinds::each<level::random_access>([&](auto make) {
    auto doubled = hs::ranges::subrange(make(numbers), make(numbers + 4)) |
                   views::transform(twice);
    CHECK_EQ(doubled.size(), 4U);
    CHECK_EQ(doubled[3], 8);
    CHECK_EQ(doubled.back(), 8);
    jumps(doubled.begin(), doubled.end(), numbers);
    const auto &same = doubled;
    jumps(same.begin(), same.end(), numbers);
    // The iterators of the view and of the constant view go together.
    CHECK(doubled.begin() == same.begin() && same.end() == doubled.end());
    CHECK(doubled.begin() < same.end() && same.end() > doubled.begin());
    CHECK_EQ(same.end() - doubled.begin(), 4);
  });
  auto doubled = numbers | views::transform(twice);
  const auto &same = doubled;
  CHECK((doubled.begin() <=> doubled.end()) == std::strong_ordering::less);
  CHECK((doubled.end() <=> same.begin()) == std::strong_ordering::greater);
}

CONSTEXPR_TEST(ranges, transform_ends_at_a_sentinel) {
  int numbers[] = {1, 2, 3, 4};
  using walker = kinds::walker<int, hs::forward_iterator_tag>;
  auto doubled = hs::ranges::subrange(walker{numbers}, at_place{numbers + 4}) |
                 views::transform(twice);
  const auto &same = doubled;
  static_assert(!hs::ranges::common_range<decltype(doubled)>);
  int sum = 0;
  for (int n : same) {
    sum += n;
  }
  CHECK_EQ(sum, 20);
  CHECK_EQ(doubled.end() - doubled.begin(), 4);
  CHECK_EQ(doubled.begin() - same.end(), -4);
  CHECK_EQ(doubled.size(), 4U);
  hs::ranges::sentinel_t<decltype(same)> last = doubled.end();
  CHECK(last != same.begin());
  CHECK_EQ(last.base().last, numbers + 4);
}

CONSTEXPR_TEST(ranges, transform_of_what_cant_be_constant) {
  int numbers[] = {1, 2, 3, 4};
  using walker = kinds::walker<int, hs::forward_iterator_tag>;
  const hs::ranges::subrange all(walker{numbers}, at_place{numbers + 4});
  int sum = 0;
  // A filter has no begin() for a constant.
  for (int n : all | views::filter([](int n) { return n > 2; }) |
                   views::transform(twice)) {
    sum += n;
  }
  CHECK_EQ(sum, 14);
  // A function that counts can't be called for a constant view.
  auto counted = all | views::transform([sum = 0](int n) mutable {
                   sum += n;
                   return sum;
                 });
  static_assert(!hs::ranges::range<const decltype(counted)>);
  int last = 0;
  for (int n : counted) {
    last = n;
  }
  CHECK_EQ(last, 10);
}

struct point {
  int x = 0;
  int y = 0;
};
CONSTEXPR_TEST(ranges, transform_gives_members) {
  point points[] = {{1, 2}, {3, 4}};
  auto ys = points | views::transform(&point::y);
  CHECK_EQ(ys[1], 4);
  *ys.begin() = 7;
  CHECK_EQ(points[0].y, 7);
  static_assert(hs::is_same_v<decltype(ys[0]), int &>);
  // An iterator to an lvalue may be moved from.
  static_assert(
      hs::is_same_v<decltype(hs::ranges::iter_move(ys.begin())), int &&>);
}

CONSTEXPR_TEST(ranges, transform_asks_only_when_it_has_to) {
  int asked = 0;
  const int numbers[] = {1, 2, 3};
  auto counted = numbers | views::transform([&asked](int n) {
                   ++asked;
                   return n;
                 });
  auto it = counted.begin();
  ++it;
  CHECK_EQ(counted.size(), 3U);
  CHECK_EQ(asked, 0);
  CHECK_EQ(*it, 2);
  CHECK_EQ(asked, 1);
}

// A lambda that keeps something can't be assigned, but a view can.
CONSTEXPR_TEST(ranges, transform_can_be_assigned) {
  const auto plus = [](int more) { return [more](int n) { return n + more; }; };
  int few[] = {1};
  int many[] = {1, 2, 3};
  auto one = hs::ranges::subrange(few) | views::transform(plus(10));
  auto other = hs::ranges::subrange(many) | views::transform(plus(20));
  one = other;
  CHECK_EQ(one[2], 23);
  CHECK_EQ(other[2], 23);
  auto third = hs::ranges::subrange(few) | views::transform(plus(30));
  one = static_cast<decltype(third) &&>(third);
  CHECK_EQ(one.size(), 1U);
  CHECK_EQ(one[0], 31);
  auto &itself = one;
  one = itself;
  CHECK_EQ(one[0], 31);
  static_assert(sizeof(one) == 3 * sizeof(int *));
}

template <class R>
using doubled = decltype(hs::declval<R>() | views::transform(twice));
template <class V> using iterator_of = hs::ranges::iterator_t<V>;
static_assert(hs::random_access_iterator<iterator_of<doubled<int (&)[3]>>>);
static_assert(!hs::contiguous_iterator<iterator_of<doubled<int (&)[3]>>>);
static_assert(hs::ranges::common_range<const doubled<int (&)[3]>>);
static_assert(sizeof(doubled<int (&)[3]>) == sizeof(int *));
// As with std, a temporary can be moved on.
static_assert(
    hs::is_same_v<decltype(hs::declval<iterator_of<doubled<int (&)[3]>>>()++),
                  iterator_of<doubled<int (&)[3]>>>);

struct only_changing {
  int operator()(int n) { return n; }
};
template <class R, class F>
concept transforms = requires(R &&range, F &&f) {
  static_cast<R &&>(range) | views::transform(static_cast<F &&>(f));
};
static_assert(transforms<int (&)[3], only_changing>);
static_assert(!transforms<int (&)[3], void (*)(int)>);
static_assert(!transforms<int (&)[3], int (*)(int *)>);
static_assert(!transforms<int, decltype(twice)>);
using changing =
    decltype(hs::declval<int (&)[3]>() | views::transform(only_changing()));
static_assert(!hs::ranges::range<const changing>);

#if HEADSTART_ASKS_STD
template <class V> consteval auto levels() {
  using it = std::ranges::iterator_t<V>;
  if constexpr (requires { typename it::iterator_category; }) {
    return std::type_identity<std::pair<typename it::iterator_concept,
                                        typename it::iterator_category>>();
  } else {
    return std::type_identity<typename it::iterator_concept>();
  }
}
template <class R, class F> consteval bool is_like_std() {
  using ours = decltype(hs::declval<R>() | views::transform(F()));
  using theirs = decltype(hs::declval<R>() | std::views::transform(F()));
  using it = std::ranges::iterator_t<ours>;
  using other = std::ranges::iterator_t<theirs>;
  static_assert(sizeof(ours) == sizeof(theirs));
  static_assert(sizeof(it) == sizeof(other));
  static_assert(
      std::is_same_v<decltype(levels<ours>()), decltype(levels<theirs>())>);
  static_assert(
      std::is_same_v<std::iter_value_t<it>, std::iter_value_t<other>>);
  static_assert(
      std::is_same_v<std::iter_reference_t<it>, std::iter_reference_t<other>>);
  static_assert(std::ranges::sized_range<ours> ==
                std::ranges::sized_range<theirs>);
  static_assert(std::ranges::range<const ours> ==
                std::ranges::range<const theirs>);
  static_assert(noexcept(*hs::declval<it &>()) ==
                noexcept(*hs::declval<other &>()));
  return true;
}
using itself = decltype([](int &n) noexcept -> int & { return n; });
static_assert(is_like_std<int (&)[4], decltype(twice)>());
static_assert(is_like_std<int (&)[4], itself>());
static_assert(is_like_std<const hs::vector<int> &, decltype(twice)>());
static_assert(is_like_std<hs::vector<int>, decltype(twice)>());
static_assert(is_like_std<
              hs::ranges::subrange<kinds::walker<int, std::input_iterator_tag>>,
              itself>());
static_assert(
    is_like_std<
        hs::ranges::subrange<kinds::walker<int, std::forward_iterator_tag>>,
        itself>());
#endif
} // namespace

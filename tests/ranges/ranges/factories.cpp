// Views that aren't made of another range.
// needs: c++20
#include "../../algorithms/kinds.hpp"

#include <headstart/ranges.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;
namespace views = hs::views;

namespace {
CONSTEXPR_TEST(ranges, empty_view_has_nothing) {
  constexpr auto nothing = views::empty<int>;
  static_assert(hs::ranges::borrowed_range<decltype(nothing)>);
  static_assert(nothing.size() == 0 && nothing.empty() && !nothing);
  CHECK(nothing.begin() == nothing.end());
  CHECK(nothing.data() == nullptr);
  for (const int n : nothing) {
    CHECK_EQ(n, n + 1);
  }
}

template <class T>
concept has_empty = requires { views::empty<T>; };
static_assert(has_empty<const int> && !has_empty<int &> && !has_empty<void>);

/// It counts how often it is copied and moved.
struct counted {
  int copies = 0;
  int moves = 0;
  constexpr counted() = default;
  constexpr counted(int c, int m) : copies(c), moves(m) {}
  constexpr counted(const counted &o) : copies(o.copies + 1), moves(o.moves) {}
  constexpr counted(counted &&o) noexcept
      : copies(o.copies), moves(o.moves + 1) {}
  counted &operator=(const counted &) = default;
  counted &operator=(counted &&) = default;
  ~counted() = default;
};
struct only_moves {
  int value;
  constexpr explicit only_moves(int n) : value(n) {}
  only_moves(only_moves &&) = default;
  only_moves &operator=(only_moves &&) = default;
};
struct stays {
  stays() = default;
  stays(stays &&) = delete;
};

CONSTEXPR_TEST(ranges, single_view_has_one_value) {
  auto one = views::single(5);
  static_assert(hs::is_same_v<decltype(one), hs::ranges::single_view<int>>);
  static_assert(hs::ranges::contiguous_range<decltype(one)>);
  static_assert(hs::ranges::contiguous_range<const decltype(one)>);
  static_assert(!hs::ranges::borrowed_range<decltype(one)>);
  static_assert(sizeof(one) == sizeof(int));
  static_assert(decltype(one)::size() == 1 && !decltype(one)::empty());
  CHECK_EQ(one.end() - one.begin(), 1);
  one.front() = 7;
  const auto copy = one;
  CHECK_EQ(copy[0], 7);
  CHECK_EQ(*copy.begin(), 7);
  CHECK_EQ(copy.data(), copy.end() - 1);
  CHECK_EQ(hs::ranges::single_view<int>().back(), 0);
}

CONSTEXPR_TEST(ranges, single_view_makes_its_value_in_place) {
  const hs::ranges::single_view<counted> placed(hs::in_place, 10, 20);
  CHECK_EQ(placed.front().copies, 10);
  CHECK_EQ(placed.front().moves, 20);
  const counted value;
  CHECK_EQ(views::single(value).front().copies, 1);
  CHECK_EQ(views::single(value).front().moves, 0);
  CHECK_EQ(views::single(counted()).front().copies, 0);
  CHECK_EQ(views::single(counted()).front().moves, 1);
  const auto moved = views::single(only_moves(3));
  CHECK_EQ(moved.front().value, 3);
}

template <class T>
concept has_single =
    requires(T &&value) { views::single(static_cast<T &&>(value)); };
static_assert(has_single<only_moves> && !has_single<only_moves &>);
static_assert(!has_single<stays>);
static_assert(noexcept(views::single(1)));
static_assert(!noexcept(views::single(hs::declval<const counted &>())));
// A text becomes a pointer, as an argument of a function does.
static_assert(hs::is_same_v<decltype(views::single("text")),
                            hs::ranges::single_view<const char *>>);
static_assert(!hs::is_convertible_v<int, hs::ranges::single_view<int>>);
} // namespace

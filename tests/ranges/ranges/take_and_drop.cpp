// The first elements of a range, and all but the first ones.
// needs: c++20
#include "../../algorithms/kinds.hpp"

#include <headstart/ranges.hpp>
#include <headstart/span.hpp>
#include <headstart/string_view.hpp>
#include <headstart/vector.hpp>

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
constexpr auto is_small = [](int n) { return n < 3; };
/// An end of another type than the iterators.
struct at_zero {
  template <class Tag>
  friend constexpr bool operator==(const kinds::walker<int, Tag> &it, at_zero) {
    return *it == 0;
  }
  friend constexpr bool operator==(const int *it, at_zero) { return *it == 0; }
};

/// The only one that reads a row of numbers. After a move the old one has none
/// left.
struct reader {
  using value_type = int;
  using difference_type = hs::ptrdiff_t;
  using iterator_concept = hs::input_iterator_tag;

  constexpr reader(const int *first, hs::ptrdiff_t count)
      : at(first), left(count) {}
  constexpr reader(reader &&other) noexcept : at(other.at), left(other.left) {
    other.left = 0;
  }
  constexpr reader &operator=(reader &&other) noexcept {
    at = other.at;
    left = other.left;
    other.left = 0;
    return *this;
  }
  ~reader() = default;

  constexpr const int &operator*() const { return *at; }
  constexpr reader &operator++() {
    ++at;
    --left;
    return *this;
  }
  constexpr void operator++(int) { ++*this; }
  [[maybe_unused]] friend constexpr bool operator==(const reader &it,
                                                    hs::default_sentinel_t) {
    return it.left == 0;
  }
  [[maybe_unused]] friend constexpr hs::ptrdiff_t
  operator-(const reader &it, hs::default_sentinel_t) {
    return -it.left;
  }
  friend constexpr hs::ptrdiff_t operator-(hs::default_sentinel_t,
                                           const reader &it) {
    return it.left;
  }

private:
  const int *at;
  hs::ptrdiff_t left;
};

template <class Range> constexpr bool shows(Range &&range, auto... wanted) {
  const int all[] = {wanted..., 0};
  const int *next = all;
  for (int n : range) {
    if (next == all + sizeof...(wanted) || n != *next++) {
      return false;
    }
  }
  return next == all + sizeof...(wanted);
}

CONSTEXPR_TEST(ranges, take_shows_the_first_elements) {
  int numbers[] = {1, 2, 3, 4, 0};
  kinds::each<level::input>([&](auto make) {
    hs::ranges::subrange part(make(numbers), make(numbers + 4));
    CHECK(shows(part | views::take(0)));
    CHECK(shows(part | views::take(3), 1, 2, 3));
    CHECK(shows(views::take(part, 3), 1, 2, 3));
    CHECK(shows(part | views::take(4), 1, 2, 3, 4));
    CHECK(shows(part | views::take(9), 1, 2, 3, 4));
    CHECK(shows(part | views::take(3) | views::take(2), 1, 2));
    CHECK(shows(hs::ranges::subrange(make(numbers), at_zero()) | views::take(3),
                1, 2, 3));
  });
  const auto until_zero = hs::ranges::subrange(
      kinds::walker<int, hs::forward_iterator_tag>{numbers}, at_zero());
  CHECK(shows(until_zero | views::take(9), 1, 2, 3, 4));
}

CONSTEXPR_TEST(ranges, take_asks_for_the_size_before_it_reads) {
  const int numbers[] = {1, 2, 3, 4};
  const auto row = [&] {
    return hs::ranges::subrange(reader(numbers, 4), hs::default_sentinel);
  };
  CHECK(shows(row() | views::take(3), 1, 2, 3));
  CHECK(shows(row() | views::take(4), 1, 2, 3, 4));
  CHECK(shows(row() | views::take(9), 1, 2, 3, 4));
}

CONSTEXPR_TEST(ranges, drop_shows_the_others) {
  int numbers[] = {1, 2, 3, 4, 0};
  kinds::each<level::input>([&](auto make) {
    hs::ranges::subrange part(make(numbers), make(numbers + 4));
    CHECK(shows(part | views::drop(0), 1, 2, 3, 4));
    CHECK(shows(part | views::drop(3), 4));
    CHECK(shows(views::drop(part, 3), 4));
    CHECK(shows(part | views::drop(4)));
    CHECK(shows(part | views::drop(9)));
    CHECK(shows(part | views::drop(1) | views::drop(2), 4));
    CHECK(shows(part | views::drop(1) | views::take(2), 2, 3));
  });
  const auto until_zero = hs::ranges::subrange(
      kinds::walker<int, hs::forward_iterator_tag>{numbers}, at_zero());
  CHECK(shows(until_zero | views::drop(3), 4));
  CHECK(shows(until_zero | views::drop(9)));
}

CONSTEXPR_TEST(ranges, take_while_ends_at_the_first_no) {
  int numbers[] = {1, 2, 3, 1, 0};
  kinds::each<level::input>([&](auto make) {
    hs::ranges::subrange part(make(numbers), make(numbers + 4));
    CHECK(shows(part | views::take_while(is_small), 1, 2));
    CHECK(shows(views::take_while(part, is_small), 1, 2));
    CHECK(
        shows(part | views::take_while([](int) { return true; }), 1, 2, 3, 1));
    CHECK(shows(part | views::take_while([](int n) { return n > 1; })));
    CHECK(shows(part | views::drop_while(is_small), 3, 1));
    CHECK(shows(views::drop_while(part, is_small), 3, 1));
    CHECK(shows(part | views::drop_while([](int) { return true; })));
    CHECK(shows(part | views::drop_while([](int n) { return n > 1; }), 1, 2, 3,
                1));
  });
  const auto small = numbers | views::take_while(is_small);
  CHECK(shows(small, 1, 2));
  CHECK_EQ(small.base().size(), 5U);
  CHECK(small.pred()(2));
  CHECK((numbers | views::drop_while(is_small)).pred()(2));
}

CONSTEXPR_TEST(ranges, take_and_drop_know_their_size) {
  int numbers[] = {1, 2, 3, 4};
  CHECK_EQ((numbers | views::take(3)).size(), 3U);
  CHECK_EQ((numbers | views::take(9)).size(), 4U);
  CHECK_EQ((numbers | views::drop(3)).size(), 1U);
  CHECK_EQ((numbers | views::drop(9)).size(), 0U);
  CHECK((numbers | views::drop(9)).empty());
  const auto first = numbers | views::take(2);
  CHECK_EQ(first[1], 2);
  CHECK_EQ(first.back(), 2);
  CHECK_EQ(first.data(), numbers + 0);
  CHECK_EQ(first.base().size(), 4U);
  const auto last = numbers | views::drop(2);
  CHECK_EQ(last[1], 4);
  CHECK_EQ(last.front(), 3);
  CHECK_EQ(last.data(), numbers + 2);
}

/// A row that says its size with fewer bits than it takes to walk through it.
struct short_row {
  const int *first;
  unsigned char count;

  [[nodiscard]] constexpr const int *begin() const { return first; }
  [[nodiscard]] constexpr const int *end() const { return first + count; }
  [[nodiscard]] constexpr unsigned char size() const { return count; }
};
CONSTEXPR_TEST(ranges, take_and_drop_count_what_they_show) {
  const int numbers[] = {1, 2, 3, 4};
  const short_row row{numbers, 4};
  const auto first = row | views::take(256 + 2);
  CHECK(shows(first, 1, 2, 3, 4));
  CHECK(first.size() == 4);
  const auto last = row | views::drop(256 + 2);
  CHECK(shows(last));
  CHECK(last.size() == 0);
  CHECK((row | views::take(3)).size() == 3);
  CHECK((row | views::drop(3)).size() == 1);
}

// What a user has already stays what it is.
template <class V, class Wanted>
constexpr bool stays =
    hs::is_same_v<decltype(hs::declval<V>() | views::take(1)), Wanted> &&
    hs::is_same_v<decltype(hs::declval<V>() | views::drop(1)), Wanted>;
static_assert(stays<hs::span<int>, hs::span<int>>);
static_assert(stays<hs::span<int, 4> &, hs::span<int>>);
static_assert(stays<hs::string_view, hs::string_view>);
static_assert(stays<const hs::string_view &, hs::string_view>);
static_assert(stays<hs::ranges::subrange<int *>, hs::ranges::subrange<int *>>);
static_assert(stays<hs::ranges::empty_view<int>, hs::ranges::empty_view<int>>);
CONSTEXPR_TEST(ranges, take_and_drop_keep_the_kind_of_view) {
  int numbers[] = {1, 2, 3, 4};
  const hs::span<int> all(numbers);
  CHECK_EQ((all | views::take(3)).size(), 3U);
  CHECK_EQ((all | views::take(9)).size(), 4U);
  CHECK_EQ((all | views::drop(3)).data(), numbers + 3);
  CHECK((all | views::drop(9)).empty());
  const hs::string_view text = "headstart";
  CHECK((text | views::take(4)) == "head");
  CHECK((text | views::drop(4)) == "start");
  CHECK((text | views::drop(4) | views::take(9)) == "start");
  const hs::ranges::subrange part(numbers + 0, numbers + 4);
  CHECK_EQ((part | views::take(3)).end(), numbers + 3);
  CHECK_EQ((part | views::drop(3)).begin(), numbers + 3);
  CHECK((hs::ranges::empty_view<int>() | views::take(3)).empty());
  CHECK((hs::ranges::empty_view<int>() | views::drop(3)).empty());
}

/// A subrange can know its size though its ends don't.
CONSTEXPR_TEST(ranges, drop_tells_the_size_on) {
  int numbers[] = {1, 2, 3, 0};
  using walk = kinds::walker<int, hs::random_access_iterator_tag>;
  const hs::ranges::subrange<walk, at_zero, hs::ranges::subrange_kind::sized>
      part(walk{numbers}, at_zero(), 3);
  const auto last = part | views::drop(1);
  static_assert(hs::is_same_v<decltype(last), decltype(part)>);
  CHECK_EQ(last.size(), 2U);
  CHECK(shows(last, 2, 3));
  CHECK_EQ((part | views::drop(9)).size(), 0U);
  CHECK(shows(part | views::take(2), 1, 2));
}

CONSTEXPR_TEST(ranges, drop_walks_once) {
  int steps = 0;
  int numbers[] = {1, 2, 3, 4};
  auto counted = numbers | views::filter([&steps](int) {
                   ++steps;
                   return true;
                 }) |
                 views::drop(2);
  CHECK_EQ(*counted.begin(), 3);
  const int before = steps;
  CHECK_EQ(*counted.begin(), 3);
  CHECK_EQ(steps, before);
}

template <class V> using iterator_of = hs::ranges::iterator_t<V>;
using walks =
    hs::ranges::subrange<kinds::walker<int, hs::forward_iterator_tag>>;
using taken = decltype(hs::declval<walks>() | views::take(1));
using dropped = decltype(hs::declval<walks>() | views::drop(1));
static_assert(hs::forward_iterator<iterator_of<taken>>);
static_assert(hs::ranges::range<const taken>);
static_assert(hs::ranges::view<taken>);
static_assert(hs::ranges::view<dropped>);
static_assert(!hs::ranges::range<const dropped>);
static_assert(hs::ranges::borrowed_range<taken>);
static_assert(hs::ranges::borrowed_range<dropped>);

template <class R, class Adaptor>
concept takes = requires(R &&range, Adaptor adaptor) {
  static_cast<R &&>(range) | adaptor;
};
static_assert(takes<int (&)[3], decltype(views::take(1))>);
static_assert(!takes<int, decltype(views::take(1))>);
static_assert(!takes<int (&)[3], decltype(views::take(hs::string_view()))>);
static_assert(!takes<int (&)[3], decltype(views::take_while(1))>);
static_assert(!takes<int, decltype(views::drop(1))>);
static_assert(!takes<int (&)[3], decltype(views::drop_while(1))>);

#if HEADSTART_ASKS_STD
/// What remembers a place may be larger: libstdc++ counts the steps to it if
/// the range can jump.
template <class Ours, class Theirs, bool Remembers = false>
consteval bool alike() {
  using it = std::ranges::iterator_t<Ours>;
  using other = std::ranges::iterator_t<Theirs>;
  static_assert(Remembers || sizeof(Ours) == sizeof(Theirs));
  static_assert(
      std::is_same_v<std::iter_reference_t<it>, std::iter_reference_t<other>>);
  static_assert(std::ranges::random_access_range<Ours> ==
                std::ranges::random_access_range<Theirs>);
  static_assert(std::ranges::forward_range<Ours> ==
                std::ranges::forward_range<Theirs>);
  static_assert(std::ranges::common_range<Ours> ==
                std::ranges::common_range<Theirs>);
  static_assert(std::ranges::sized_range<Ours> ==
                std::ranges::sized_range<Theirs>);
  static_assert(std::ranges::range<const Ours> ==
                std::ranges::range<const Theirs>);
  return true;
}
template <class R> consteval bool is_like_std() {
  return alike<decltype(hs::declval<R>() | views::take(1)),
               decltype(hs::declval<R>() | std::views::take(1))>() &&
         alike<decltype(hs::declval<R>() | views::drop(1)),
               decltype(hs::declval<R>() | std::views::drop(1))>() &&
         alike<decltype(hs::declval<R>() | views::take_while(is_small)),
               decltype(hs::declval<R>() |
                        std::views::take_while(is_small))>() &&
         alike<decltype(hs::declval<R>() | views::drop_while(is_small)),
               decltype(hs::declval<R>() | std::views::drop_while(is_small)),
               true>();
}
static_assert(is_like_std<int (&)[4]>());
static_assert(is_like_std<const hs::vector<int> &>());
static_assert(is_like_std<hs::vector<int>>());
static_assert(
    is_like_std<
        hs::ranges::subrange<kinds::walker<int, std::forward_iterator_tag>>>());
#endif
} // namespace

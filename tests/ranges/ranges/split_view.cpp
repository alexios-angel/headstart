// The parts between marks.
// needs: c++20
#include "../../algorithms/kinds.hpp"
#include "like_std.hpp"

#include <headstart/ranges.hpp>
#include <headstart/string_view.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;
namespace views = hs::views;
using hs::string_view;
using hs::detail::level;

namespace {
/// Whether the parts of a text are these.
template <class View>
constexpr bool shows(View &&parts, std::initializer_list<string_view> wanted) {
  auto next = wanted.begin();
  for (auto part : parts) {
    if (next == wanted.end() || part.size() != next->size() ||
        string_view(part.data(), part.size()) != *next++) {
      return false;
    }
  }
  return next == wanted.end();
}

CONSTEXPR_TEST(ranges, split_gives_the_parts_between_marks) {
  const string_view text = "one,two,,three";
  CHECK(shows(text | views::split(','), {"one", "two", "", "three"}));
  CHECK(shows(views::split(text, ','), {"one", "two", "", "three"}));
  CHECK(shows(text | views::split(string_view(",,")), {"one,two", "three"}));
  CHECK(shows(text | views::split('x'), {"one,two,,three"}));
  CHECK(shows(text | views::split(string_view("two,,three!")), {text}));
  // It is long enough for a search with many letters at once.
  const string_view list = "a list of several words with a longer one at last";
  CHECK(shows(list | views::split(' '),
              {"a", "list", "of", "several", "words", "with", "a", "longer",
               "one", "at", "last"}));
  CHECK(shows(list | views::split(string_view("with a")),
              {"a list of several words ", " longer one at last"}));
}

CONSTEXPR_TEST(ranges, split_has_a_part_on_each_side_of_a_mark) {
  CHECK(shows(string_view(",a,") | views::split(','), {"", "a", ""}));
  CHECK(shows(string_view(",") | views::split(','), {"", ""}));
  CHECK(shows(string_view(",,") | views::split(string_view(",,")), {"", ""}));
  CHECK(shows(string_view("") | views::split(','), {}));
  CHECK(shows(string_view("") | views::split(string_view("")), {}));
  // A mark that is longer than the text, or than what is left of it.
  CHECK(shows(string_view("ab") | views::split(string_view("abc")), {"ab"}));
  CHECK(shows(string_view("") | views::split(string_view("abc")), {}));
  CHECK(shows(string_view("abc-ab") | views::split(string_view("abc")),
              {"", "-ab"}));
  // Nothing is between all letters, but not behind the end of nothing.
  CHECK(shows(string_view("abc") | views::split(string_view("")),
              {"a", "b", "c"}));
  auto nothing = views::empty<int> | views::split(views::empty<int>);
  CHECK(nothing.begin() == nothing.end());
}

/// An end of another type than the iterators.
struct at_zero {
  template <class Tag>
  friend constexpr bool operator==(const kinds::walker<int, Tag> &it, at_zero) {
    return *it == 0;
  }
};
template <class View> constexpr int digits_of(View &&parts) {
  int digits = 0;
  for (auto part : parts) {
    for (const int n : part) {
      digits = 10 * digits + n;
    }
    digits = 10 * digits + 9;
  }
  return digits;
}
CONSTEXPR_TEST(ranges, split_takes_every_range_that_lasts) {
  int numbers[] = {1, 5, 5, 2, 3, 5, 0};
  const int two[] = {5, 5};
  kinds::each<level::forward>([&](auto make) {
    const hs::ranges::subrange part(make(numbers), make(numbers + 6));
    CHECK_EQ(digits_of(part | views::split(5)), 199'239'9);
    CHECK_EQ(digits_of(views::split(part, two)), 192'359);
  });
  const auto until_zero = hs::ranges::subrange(
      kinds::walker<int, hs::forward_iterator_tag>{numbers}, at_zero());
  CHECK_EQ(digits_of(until_zero | views::split(5)), 199'239'9);
  CHECK_EQ(digits_of(views::split(until_zero, two)), 192'359);
  const hs::ranges::subrange behind(numbers + 0, numbers + 5);
  CHECK_EQ(digits_of(behind | views::split(views::single(5))), 199'239);
}

CONSTEXPR_TEST(ranges, split_can_be_kept) {
  auto parts = string_view("a-bc-") | views::split('-');
  auto it = parts.begin();
  const auto first = it++;
  CHECK(first == parts.begin());
  CHECK(it != first);
  CHECK_EQ(*(*it).begin(), 'b');
  CHECK_EQ(it.base() - first.base(), 2);
  ++it;
  // The last part is empty, and yet it isn't the end.
  CHECK((*it).empty());
  CHECK(it.base() == parts.base().end());
  CHECK(it != parts.end());
  ++it;
  CHECK(it == parts.end());
  // One can write through it.
  int numbers[] = {1, 0, 2};
  for (auto part : numbers | views::split(0)) {
    *part.begin() += 5;
  }
  CHECK_EQ(numbers[0], 6);
  CHECK_EQ(numbers[2], 7);
}

/// A number that says how often it was compared.
struct counted {
  int value = 0;
  int *asked = nullptr;
  friend constexpr bool operator==(const counted &a, const counted &b) {
    ++*a.asked;
    return a.value == b.value;
  }
};
CONSTEXPR_TEST(ranges, split_looks_for_the_first_mark_once) {
  int asked = 0;
  const counted values[] = {{1, &asked}, {2, &asked}, {0, &asked}};
  auto parts = values | views::split(counted{0, &asked});
  CHECK_EQ(asked, 0);
  CHECK_EQ((*parts.begin()).size(), 2U);
  CHECK_EQ(asked, 3);
  CHECK_EQ((*parts.begin()).size(), 2U);
  CHECK_EQ(asked, 3);
  auto copy = parts;
  CHECK_EQ((*copy.begin()).size(), 2U);
  CHECK_EQ(asked, 6);
}

template <class R, class Mark>
concept splits = requires(R &&range, Mark &&mark) {
  static_cast<R &&>(range) | views::split(static_cast<Mark &&>(mark));
};
static_assert(splits<string_view, char>);
static_assert(splits<string_view, string_view>);
static_assert(!splits<string_view, string_view *>);
static_assert(
    !splits<hs::ranges::subrange<kinds::walker<int, hs::input_iterator_tag>>,
            int>);
static_assert(!splits<int, int>);
using on_commas = decltype(string_view() | views::split(','));
static_assert(!hs::ranges::range<const on_commas>);
static_assert(hs::ranges::common_range<on_commas>);
static_assert(!hs::ranges::bidirectional_range<on_commas>);

#if HEADSTART_ASKS_STD
template <class View>
using levels_of = decltype(like_std::levels<std::ranges::iterator_t<View>>());
template <class R, class Mark>
constexpr bool is_like_std = std::is_same_v<
    levels_of<decltype(hs::declval<R>() | views::split(hs::declval<Mark>()))>,
    levels_of<decltype(hs::declval<R>() |
                       std::views::split(hs::declval<Mark>()))>>;
static_assert(is_like_std<string_view, char>);
static_assert(is_like_std<const hs::vector<int> &, int>);
static_assert(is_like_std<hs::vector<int>, int>);
#endif
} // namespace

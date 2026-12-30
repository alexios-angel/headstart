// The parts between marks, found on the way.
// needs: c++20
#include "../../algorithms/kinds.hpp"
#include "like_std.hpp"

#include <headstart/ranges.hpp>
#include <headstart/string_view.hpp>
#include <headstart/utility.hpp>

namespace hs = headstart;
namespace hr = headstart::ranges;
namespace views = hs::views;
using hs::string_view;
using hs::detail::level;

namespace {
template <class Part> constexpr bool is_word(Part &&part, string_view word) {
  for (char letter : part) {
    if (word.empty() || letter != word.front()) {
      return false;
    }
    word.remove_prefix(1);
  }
  return word.empty();
}
/// Whether the parts of a text are these.
template <class View>
constexpr bool shows(View &&parts, std::initializer_list<string_view> wanted) {
  auto next = wanted.begin();
  for (auto part : parts) {
    if (next == wanted.end() || !is_word(part, *next++)) {
      return false;
    }
  }
  return next == wanted.end();
}
/// A text that can be gone through once.
constexpr auto once(string_view text) {
  const kinds::maker<hs::input_iterator_tag> make;
  return hr::subrange(make(text.data()), make(text.data() + text.size()));
}
} // namespace

CONSTEXPR_TEST(ranges, lazy_split_gives_the_parts_between_marks) {
  const string_view text = "one,two,,three";
  CHECK(shows(text | views::lazy_split(','), {"one", "two", "", "three"}));
  CHECK(shows(views::lazy_split(text, ','), {"one", "two", "", "three"}));
  CHECK(
      shows(text | views::lazy_split(string_view(",,")), {"one,two", "three"}));
  CHECK(shows(text | views::lazy_split('x'), {text}));
  CHECK(shows(text | views::lazy_split(string_view("three!")), {text}));
  CHECK(
      shows(text | views::lazy_split(string_view(",one,two,,three!")), {text}));

  CHECK(shows(string_view(",a,") | views::lazy_split(','), {"", "a", ""}));
  CHECK(shows(string_view("--") | views::lazy_split(string_view("--")),
              {"", ""}));
  CHECK(shows(string_view() | views::lazy_split(','), {}));
  // Nothing as a mark is between all letters.
  CHECK(shows(string_view("abc") | views::lazy_split(string_view()),
              {"a", "b", "c"}));
  CHECK(shows(string_view("abc") | views::lazy_split(views::empty<char>),
              {"a", "b", "c"}));
  // The first letters of a mark aren't one.
  CHECK(shows(string_view("aaab") | views::lazy_split(string_view("aab")),
              {"a", ""}));
}

CONSTEXPR_TEST(ranges, lazy_split_reads_only_once) {
  CHECK(shows(once("one,two,,three") | views::lazy_split(','),
              {"one", "two", "", "three"}));
  CHECK(shows(once(",a,") | views::lazy_split(','), {"", "a", ""}));
  CHECK(shows(once("abc") | views::lazy_split(','), {"abc"}));
  CHECK(shows(once("") | views::lazy_split(','), {}));
  CHECK(shows(once("abc") | views::lazy_split(views::empty<char>),
              {"a", "b", "c"}));

  // Nobody has to read a part to its end, or at all.
  auto parts = once("one,two,three") | views::lazy_split(',');
  auto it = parts.begin();
  auto letters = (*it).begin();
  ++letters;
  CHECK_EQ(*letters, 'n');
  ++it;
  ++it;
  CHECK_EQ(*(*it).begin(), 't');
  CHECK(*++(*it).begin() == 'h');
  it++;
  CHECK(it == parts.end());
}

CONSTEXPR_TEST(ranges, lazy_split_works_with_iterators_of_each_kind) {
  const string_view text = "a--bc--";
  kinds::each<level::forward>([&](auto make) {
    const auto all =
        hr::subrange(make(text.data()), make(text.data() + text.size()));
    CHECK(shows(all | views::lazy_split(string_view("--")), {"a", "bc", ""}));
    const auto parts = all | views::lazy_split('-');
    CHECK(shows(parts, {"a", "", "bc", "", ""}));
    auto it = parts.begin();
    const auto first = it++;
    CHECK(first == parts.begin() && it != first);
    CHECK_EQ(hr::distance(parts), 5);
    CHECK(hr::next(it, 4) == parts.end());
  });
  kinds::each<level::input>([&](auto make) {
    auto all = hr::subrange(make(text.data()), make(text.data() + text.size()));
    CHECK(shows(all | views::lazy_split('-'), {"a", "", "bc", "", ""}));
  });
}

CONSTEXPR_TEST(ranges, parts_can_be_read_again_and_changed) {
  char text[] = {'a', 'b', ' ', 'c', 'd'};
  auto words = text | views::lazy_split(' ');
  auto word = *++words.begin();
  auto letter = word.begin();
  CHECK(letter.base() == text + 3);
  const auto before = letter++;
  CHECK(before == word.begin() && letter != before);
  CHECK(letter != word.end() && ++letter == word.end());
  for (auto part : words) {
    hr::iter_swap(part.begin(), hr::next(part.begin()));
  }
  CHECK_EQ(text[0], 'b');
  CHECK_EQ(text[4], 'c');
  static_assert(hs::same_as<decltype(hr::iter_move(letter)), char &&>);
  static_assert(noexcept(hr::iter_move(letter)));

  // A constant view has iterators of another type.
  auto more = views::lazy_split(hr::subrange(text) | views::take(5), ' ');
  auto constant = hs::as_const(more).begin();
  constant = more.begin();
  CHECK(constant == hs::as_const(more).begin());
  CHECK(more.base().begin() == text);
}

namespace {
template <class R, class Mark>
concept splits =
    requires(R range, Mark mark) { views::lazy_split(range, mark); };
using text_once = decltype(once(""));
static_assert(splits<string_view, char> && splits<string_view, string_view>);
static_assert(splits<text_once, char> && !splits<text_once, string_view>);
static_assert(!splits<string_view, int *>);

using lazy = decltype(string_view() | views::lazy_split(','));
static_assert(hr::forward_range<lazy> && !hr::bidirectional_range<lazy>);
static_assert(hr::common_range<lazy> && hr::view<lazy>);
static_assert(hr::forward_range<hr::range_value_t<lazy>>);
static_assert(!hr::sized_range<hr::range_value_t<lazy>>);
using lazy_once = decltype(once("") | views::lazy_split(','));
static_assert(hr::input_range<lazy_once> && !hr::forward_range<lazy_once>);
static_assert(!hr::forward_range<hr::range_value_t<lazy_once>>);

#if HEADSTART_ASKS_STD
template <class Ours, class Theirs> consteval bool is_like_std() {
  static_assert(like_std::have_alike_parts<Ours, Theirs>());
  return like_std::have_same_iterators<
      std::ranges::iterator_t<std::ranges::range_value_t<Ours>>,
      std::ranges::iterator_t<std::ranges::range_value_t<Theirs>>>();
}
static_assert(is_like_std<hr::lazy_split_view<hs::string_view, hs::string_view>,
                          std::ranges::lazy_split_view<std::string_view,
                                                       std::string_view>>());
static_assert(
    is_like_std<hr::lazy_split_view<hs::string_view, hr::single_view<char>>,
                std::ranges::lazy_split_view<
                    std::string_view, std::ranges::single_view<char>>>());
#endif
} // namespace

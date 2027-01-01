#include "check.hpp"
#include "say.hpp"
#include <headstart/array.hpp>
#include <headstart/optional.hpp>
#include <headstart/queue.hpp>
#include <headstart/stack.hpp>
#include <headstart/thread.hpp>
#include <headstart/tuple.hpp>
#include <headstart/type_traits.hpp>
#include <headstart/utility.hpp>
#include <headstart/vector.hpp>

namespace {

/// A range of three elements. `Tag` tells the kinds of it apart.
template <class T, int Tag> struct three {
  T parts[3];
  [[nodiscard]] constexpr const T *begin() const { return parts; }
  [[nodiscard]] constexpr const T *end() const { return parts + 3; }
};
using as_string = three<char, 0>;
using as_quoted = three<char, 1>;
using as_set = three<int, 2>;
using as_map = three<hs::pair<int, int>, 3>;
using as_nothing = three<int, 4>;
using with_arrows = three<int, 5>;
using with_bars = three<hs::pair<int, int>, 6>;

/// Counts down while somebody walks over it, so a const one is no range.
struct countdown {
  int left;
  struct iterator {
    int *left;
    constexpr int operator*() const { return *left; }
    constexpr iterator &operator++() {
      --*left;
      return *this;
    }
    constexpr bool operator!=(const iterator & /*end*/) const {
      return *left != 0;
    }
  };
  constexpr iterator begin() { return {&left}; }
  constexpr iterator end() { return {&left}; }
};

/// A range of itself, as a path is.
struct folder {
  [[nodiscard]] const folder *begin() const;
  [[nodiscard]] const folder *end() const;
};
struct unknown {};

template <class T, class Char = char>
constexpr bool has_formatter =
    hs::is_default_constructible_v<hs::formatter<T, Char>>;
template <class R, class = void> constexpr bool is_range_of_int = false;
template <class R>
constexpr bool is_range_of_int<
    R,
    hs::void_t<decltype(hs::declval<const hs::range_formatter<int> &>().format(
        hs::declval<const R &>(), hs::declval<hs::format_context &>()))>> =
    true;

} // namespace

template <>
inline constexpr hs::range_format hs::format_kind<as_string> =
    hs::range_format::string;
template <>
inline constexpr hs::range_format hs::format_kind<as_quoted> =
    hs::range_format::debug_string;
template <>
inline constexpr hs::range_format hs::format_kind<as_set> =
    hs::range_format::set;
template <>
inline constexpr hs::range_format hs::format_kind<as_map> =
    hs::range_format::map;
template <>
inline constexpr hs::range_format hs::format_kind<as_nothing> =
    hs::range_format::disabled;

template <> struct hs::formatter<with_arrows> : hs::range_formatter<int> {
  constexpr formatter() {
    set_separator(" -> ");
    set_brackets("<", ">");
  }
};

template <>
struct hs::formatter<with_bars> : hs::range_formatter<hs::pair<int, int>> {
  constexpr formatter() {
    set_separator(" | ");
    underlying().set_separator("=");
    underlying().set_brackets("", "");
  }
};

CONSTEXPR_20_TEST(format, write_a_range_as_the_program_says) {
  const as_string letters{{'a', '\t', 'b'}};
  CHECK_EQ(say::with("{} {:?} {:>4}", letters, letters, letters),
           "a\tb \"a\\tb\"  a\tb");
  const as_quoted quoted{{'a', '\t', 'b'}};
  CHECK_EQ(say::with("{} {:_<8}", quoted, quoted), "\"a\\tb\" \"a\\tb\"__");
  CHECK_EQ(say::with("{}", as_set{{3, 1, 2}}), "{3, 1, 2}");
  CHECK_EQ(say::with("{}", as_map{{{1, 2}, {3, 4}, {5, 6}}}),
           "{1: 2, 3: 4, 5: 6}");
}
CONSTEXPR_TEST(format, take_other_brackets) {
  const with_arrows some{{1, 2, 3}};
  CHECK_EQ(say::with("{} {:n} {::02}", some, some, some),
           "<1 -> 2 -> 3> 1 -> 2 -> 3 <01 -> 02 -> 03>");
}
// "m" takes the brackets and the separators of a map, whatever they were.
CONSTEXPR_TEST(format, write_like_a_map_after_all) {
  const with_bars some{{{1, 2}, {3, 4}, {5, 6}}};
  CHECK_EQ(say::with("{} {:n}", some, some),
           "[1=2 | 3=4 | 5=6] 1=2 | 3=4 | 5=6");
  CHECK_EQ(say::with("{:m}", some), "{1: 2, 3: 4, 5: 6}");
}
CONSTEXPR_TEST(format, write_a_range_that_changes) {
  char text[40]{};
  const char *const end = hs::format_to(text, "{}", countdown{3});
  CHECK_EQ(hs::string_view(text, static_cast<hs::size_t>(end - text)),
           "[3, 2, 1]");
}

TEST(format, ranges_without_a_formatter) {
  static_assert(!has_formatter<as_nothing>);
  static_assert(!has_formatter<folder>);
  static_assert(!has_formatter<hs::optional<int>>);
  static_assert(!has_formatter<hs::vector<unknown>>);
  static_assert(!has_formatter<hs::pair<int, unknown>>);
  static_assert(!has_formatter<hs::stack<unknown>>);
  static_assert(!has_formatter<hs::vector<int>, char16_t>);
  // wchar_t doesn't go into a text of char, and no text of char into one of
  // wchar_t. Single letters do.
  static_assert(!has_formatter<hs::wstring>);
  static_assert(!has_formatter<hs::vector<wchar_t>>);
  static_assert(!has_formatter<hs::string, wchar_t>);
  static_assert(!has_formatter<char[3], wchar_t>);
  static_assert(has_formatter<hs::vector<char>, wchar_t>);
  static_assert(is_range_of_int<hs::array<int, 2>> && is_range_of_int<int[2]>);
  static_assert(!is_range_of_int<hs::array<long, 2>> && !is_range_of_int<int>);
}

CONSTEXPR_20_TEST(format, write_stacks_and_queues) {
  hs::stack<int> pile;
  hs::queue<char> line;
  hs::priority_queue<int> sorted;
  for (const int i : {1, 3, 2}) {
    pile.push(i);
    line.push(static_cast<char>('a' + i));
    sorted.push(i);
  }
  CHECK_EQ(say::with("{} {:n} {::02}", pile, pile, pile),
           "[1, 3, 2] 1, 3, 2 [01, 03, 02]");
  CHECK_EQ(say::with("{} {:s}", line, line), "['b', 'd', 'c'] bdc");
  CHECK_EQ(say::with("{}", sorted), "[3, 1, 2]");
  CHECK_EQ(say::wide(L"{:_>11}", pile), L"__[1, 3, 2]");
}

CONSTEXPR_TEST(format, write_the_number_of_a_thread) {
  const hs::thread::id nobody;
  CHECK_EQ(say::with("{} {:>3} {:*<3} {:4}|", nobody, nobody, nobody, nobody),
           "0   0 0**    0|");
  CHECK_EQ(say::with("{:{}}", nobody, 3), "  0");
  CHECK_EQ(say::wide(L"{:2}", nobody), L" 0");
}
TEST(format, refuse_what_a_thread_has_not) {
  for (const char *const text : {"{:n}", "{:d}", "{:03}", "{:+}", "{:}}"}) {
    CHECK(say::mistake(text, hs::thread::id()) != "nothing");
  }
}

TEST(format, values_that_print_can_write_at_once) {
  static_assert(hs::enable_nonlocking_formatter_optimization<int>);
  static_assert(hs::enable_nonlocking_formatter_optimization<hs::string>);
  static_assert(hs::enable_nonlocking_formatter_optimization<hs::wstring>);
  static_assert(hs::enable_nonlocking_formatter_optimization<hs::thread::id>);
  static_assert(
      hs::enable_nonlocking_formatter_optimization<hs::pair<int, const char>>);
  static_assert(!hs::enable_nonlocking_formatter_optimization<
                hs::pair<int, hs::vector<int>>>);
  static_assert(!hs::enable_nonlocking_formatter_optimization<
                hs::pair<hs::vector<int>, int>>);
  static_assert(!hs::enable_nonlocking_formatter_optimization<
                hs::tuple<int, hs::vector<int>, int>>);
  static_assert(!hs::enable_nonlocking_formatter_optimization<hs::stack<int>>);
  static_assert(!hs::enable_nonlocking_formatter_optimization<unknown>);
  static_assert(!hs::enable_nonlocking_formatter_optimization<char16_t>);
}

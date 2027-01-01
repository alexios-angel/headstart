// The algorithms of ranges:: as most programs call them, with the containers
// of Headstart.
// needs: c++20
#include "check.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/functional.hpp>
#include <headstart/iterator.hpp>
#include <headstart/list.hpp>
#include <headstart/map.hpp>
#include <headstart/numeric.hpp>
#include <headstart/ranges.hpp>
#include <headstart/string.hpp>
#include <headstart/string_view.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;
namespace ranges = headstart::ranges;
namespace views = headstart::views;

namespace {
/// A text that is compared with strings. Two arrays can't be compared any more
/// in C++26, so the functions of ranges:: refuse a text in quotes there. std
/// does the same with GCC 16.
#if HEADSTART_STANDARD > 202302L
constexpr hs::string_view text(hs::string_view letters) { return letters; }
#else
template <hs::size_t Count>
constexpr auto text(const char (&letters)[Count]) -> const char (&)[Count] {
  return letters;
}
#endif
} // namespace

CONSTEXPR_20_TEST(ranges_everyday, words) {
  hs::vector<hs::string> words = {"pear", "fig", "apple", "fig", "kiwi"};
  CHECK(ranges::find(words, text("fig")) == words.begin() + 1);
  CHECK(ranges::count(words, text("fig")) == 2 &&
        ranges::contains(words, text("kiwi")));
  ranges::sort(words);
  // The concepts compare the value with itself, too, and GCC warns of that if
  // it is an array.
  const hs::string_view word = "kiwi";
  CHECK(ranges::is_sorted(words) && ranges::binary_search(words, word));
  CHECK(ranges::lower_bound(words, word) == words.begin() + 3);
  const auto rest = ranges::unique(words);
  words.erase(rest.begin(), rest.end());
  CHECK_EQ(words.size(), 4U);
  ranges::stable_sort(words, {}, &hs::string::size);
  CHECK(ranges::fold_left(words, hs::string(), hs::plus<>()) ==
        "figkiwipearapple");
  CHECK(ranges::max(words, {}, &hs::string::size) == "apple");
  CHECK(*ranges::min_element(words) == "apple");
  CHECK(ranges::none_of(words, &hs::string::empty));
  ranges::sort(words, ranges::greater());
  CHECK(words.front() == "pear" && words.back() == "apple");
  const hs::string_view wanted[] = {"pear", "kiwi", "fig", "apple"};
  CHECK(ranges::equal(words, wanted) && ranges::starts_with(words, wanted));
  const auto others = ranges::remove(words, text("fig"));
  words.erase(others.begin(), others.end());
  ranges::replace(words, text("kiwi"), "banana");
  CHECK(words.size() == 3U && words[1] == "banana" && words[2] == "apple");
  CHECK(ranges::search_n(words, 1, text("apple")).begin() == words.begin() + 2);
  ranges::fill(words, "plum");
  CHECK_EQ(ranges::count(words, text("plum")), 3);
}

CONSTEXPR_20_TEST(ranges_everyday, characters) {
  hs::string text = "Hello, World";
  const auto rest =
      ranges::remove_if(text, [](char c) { return c == ',' || c == ' '; });
  text.erase(rest.begin(), rest.end());
  CHECK(text == "HelloWorld");
  CHECK(ranges::starts_with(text, hs::string_view("Hello")));
  CHECK(ranges::ends_with(text, hs::string_view("World")));
  const auto found = ranges::search(text, hs::string_view("lo"));
  CHECK(found.begin() - text.begin() == 3 && found.size() == 2U);
  const auto large = [](char c) {
    return c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
  };
  CHECK(ranges::equal(text, hs::string_view("helloWORLD"), {}, large, large));
  ranges::transform(text, text.begin(), large);
  ranges::replace(text, 'L', '1');
  ranges::reverse(text);
  CHECK(text == "D1ROWO11EH");
  hs::string vowels;
  ranges::copy_if(text, hs::back_inserter(vowels), [](char c) {
    return ranges::contains(hs::string_view("AEIOU"), c);
  });
  CHECK(vowels == "OOE");
}

CONSTEXPR_20_TEST(ranges_everyday, pointers) {
  int one = 1;
  int two = 2;
  hs::vector<int *> places = {&two, nullptr, &one, nullptr};
  CHECK(ranges::find(places, nullptr) == places.begin() + 1);
  CHECK(ranges::count(places, nullptr) == 2 && ranges::contains(places, &one));
  const auto rest = ranges::remove(places, nullptr);
  places.erase(rest.begin(), rest.end());
  ranges::sort(places, {}, [](const int *place) { return *place; });
  CHECK(places.size() == 2U && places[0] == &one && places[1] == &two);
  ranges::fill(places, nullptr);
  CHECK(places[0] == nullptr && places[1] == nullptr);
}

CONSTEXPR_20_TEST(ranges_everyday, maps) {
  hs::map<hs::string, int> ages = {{"Ann", 31}, {"Bob", 25}, {"Zoe", 40}};
  using person = hs::map<hs::string, int>::value_type;
  CHECK(ranges::max_element(ages, {}, &person::second)->first == "Zoe");
  CHECK(ranges::find(ages, text("Bob"), &person::first)->second == 25);
  const auto is_low = [](int age) { return age < 32; };
  CHECK_EQ(ranges::count_if(ages, is_low, &person::second), 2);
  ranges::for_each(ages, [](int &age) { ++age; }, &person::second);
  hs::vector<int> low;
  ranges::copy(ages | views::transform(&person::second) | views::filter(is_low),
               hs::back_inserter(low));
  CHECK(low.size() == 1U && low[0] == 26);
}

CONSTEXPR_20_TEST(ranges_everyday, lists) {
  const hs::list<int> from = {5, 3, 1, 4, 2};
  hs::vector<int> row(from.size());
  ranges::copy(from, row.begin());
  ranges::sort(row, [](int &a, int &b) { return a > b; });
  CHECK(ranges::is_sorted(row, ranges::greater()));
  hs::iota(row.begin(), row.end(), 1);
  CHECK(ranges::is_permutation(row, from) && !ranges::equal(row, from));
  const auto [least, most] = ranges::minmax(from);
  CHECK(least == 1 && most == 5 && ranges::max({3, 7, 5}) == 7);
  hs::vector<int> both;
  ranges::merge(row, hs::vector<int>{2, 6}, hs::back_inserter(both));
  CHECK(both.size() == 7U && ranges::adjacent_find(both) == both.begin() + 1);
  ranges::fill(row, 7);
  CHECK(ranges::all_of(row, [](int x) { return x == 7; }));
}

// Each element is an array, which nobody can copy. Visual Studio needs
// (&row)[0][0] in place of row[0] in a constant, see docs/not-constexpr.md.
CONSTEXPR_20_TEST(ranges_everyday, tables) {
  int table[3][2] = {{1, 10}, {3, 30}, {5, 50}};
  const auto first = [](const int (&row)[2]) { return (&row)[0][0]; };
  CHECK(ranges::is_sorted(table, {}, first));
  CHECK(ranges::find(table, 3, first) == table + 1);
  CHECK(ranges::lower_bound(table, 4, {}, first) == table + 2);
  CHECK(ranges::max_element(table, {}, first) == table + 2);
  ranges::for_each(table, [](int (&row)[2]) { (&row)[0][1] = 0; });
  ranges::swap_ranges(table, table + 1, table + 2, table + 3);
  CHECK(table[0][0] == 5 && table[2][0] == 1 && table[1][1] == 0);
}

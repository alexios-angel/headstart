// The algorithms as most programs call them, with the containers of Headstart.
#include "check.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/deque.hpp>
#include <headstart/functional.hpp>
#include <headstart/iterator.hpp>
#include <headstart/list.hpp>
#include <headstart/map.hpp>
#include <headstart/numeric.hpp>
#include <headstart/set.hpp>
#include <headstart/string.hpp>
#include <headstart/string_view.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;

CONSTEXPR_20_TEST(algorithm, works_with_words) {
  hs::vector<hs::string> words = {"pear", "fig", "apple", "fig", "kiwi"};
  CHECK(hs::find(words.begin(), words.end(), "fig") == words.begin() + 1);
  CHECK_EQ(hs::count(words.begin(), words.end(), "fig"), 2);
  hs::sort(words.begin(), words.end());
  CHECK(hs::is_sorted(words.begin(), words.end()));
  CHECK(hs::binary_search(words.begin(), words.end(), "kiwi"));
  CHECK(hs::lower_bound(words.begin(), words.end(), "g") == words.begin() + 3);
  words.erase(hs::unique(words.begin(), words.end()), words.end());
  CHECK_EQ(words.size(), 4U);
  hs::stable_sort(words.begin(), words.end(),
                  [](const hs::string &a, const hs::string &b) {
                    return a.size() < b.size();
                  });
  CHECK(hs::accumulate(words.begin(), words.end(), hs::string()) ==
        "figkiwipearapple");
  hs::sort(words.begin(), words.end(), hs::greater<>());
  CHECK(words.front() == "pear" && words.back() == "apple");
  words.erase(hs::remove(words.begin(), words.end(), "kiwi"), words.end());
  hs::rotate(words.begin(), words.begin() + 1, words.end());
  CHECK(words.front() == "fig" && words.back() == "pear");
  hs::replace(words.begin(), words.end(), "fig", "nut");
  CHECK(hs::search_n(words.begin(), words.end(), 1, "nut") == words.begin());
  hs::fill(words.begin(), words.end(), "plum");
  CHECK_EQ(hs::count(words.begin(), words.end(), "plum"), 3);
}

CONSTEXPR_20_TEST(algorithm, works_with_characters) {
  hs::string text = "Hello, World";
  text.erase(hs::remove_if(text.begin(), text.end(),
                           [](char c) { return c == ',' || c == ' '; }),
             text.end());
  CHECK(text == "HelloWorld");
  hs::transform(text.begin(), text.end(), text.begin(),
                [](char c) { return c == 'l' ? 'L' : c; });
  hs::replace(text.begin(), text.end(), 'o', '0');
  hs::reverse(text.begin(), text.end());
  CHECK(text == "dLr0W0LLeH");
  const hs::string_view part = "0W0";
  CHECK(hs::search(text.begin(), text.end(), part.begin(), part.end()) ==
        text.begin() + 3);
  // It reads the same from both sides.
  CHECK(hs::equal(part.begin(), part.end(), part.rbegin()));
  hs::string small;
  hs::copy_if(text.begin(), text.end(), hs::back_inserter(small),
              [](char c) { return c >= 'a' && c <= 'z'; });
  CHECK(small == "dre");
  hs::sort(small.begin(), small.end());
  int orders = 0;
  do {
    ++orders;
  } while (hs::next_permutation(small.begin(), small.end()));
  CHECK_EQ(orders, 6);
}

CONSTEXPR_20_TEST(algorithm, works_with_pointers) {
  int one = 1;
  int two = 2;
  hs::vector<int *> places = {&two, nullptr, &one, nullptr};
  CHECK(hs::find(places.begin(), places.end(), nullptr) == places.begin() + 1);
  CHECK_EQ(hs::count(places.begin(), places.end(), nullptr), 2);
  places.erase(hs::remove(places.begin(), places.end(), nullptr), places.end());
  hs::sort(places.begin(), places.end(),
           [](const int *a, const int *b) { return *a < *b; });
  CHECK(places.size() == 2U && places[0] == &one && places[1] == &two);
  hs::fill(places.begin(), places.end(), nullptr);
  CHECK(places[0] == nullptr && places[1] == nullptr);
}

CONSTEXPR_20_TEST(algorithm, goes_from_one_container_to_another) {
  const hs::list<int> from = {5, 3, 1, 4, 2};
  hs::deque<int> row(from.begin(), from.end());
  hs::sort(row.begin(), row.end(), [](int &a, int &b) { return a > b; });
  CHECK(row.front() == 5 && row.back() == 1);
  hs::set<int> odd;
  hs::copy_if(from.begin(), from.end(), hs::inserter(odd, odd.end()),
              [](int x) { return x % 2 == 1; });
  hs::vector<int> even;
  hs::sort(row.begin(), row.end());
  hs::set_difference(row.begin(), row.end(), odd.begin(), odd.end(),
                     hs::back_inserter(even));
  CHECK(even.size() == 2U && even[0] == 2 && even[1] == 4);
  const auto [least, most] = hs::minmax_element(from.begin(), from.end());
  CHECK(*least == 1 && *most == 5 && most == from.begin());
}

CONSTEXPR_20_TEST(algorithm, works_with_maps) {
  hs::map<hs::string, int> ages = {{"Ann", 31}, {"Bob", 25}, {"Zoe", 40}};
  hs::for_each(ages.begin(), ages.end(), [](auto &one) { ++one.second; });
  CHECK(hs::any_of(ages.begin(), ages.end(),
                   [](const auto &one) { return one.second == 41; }));
  const auto oldest = hs::max_element(
      ages.begin(), ages.end(),
      [](const auto &a, const auto &b) { return a.second < b.second; });
  CHECK(oldest->first == "Zoe");
  CHECK_EQ(
      hs::accumulate(ages.begin(), ages.end(), 0,
                     [](int sum, const auto &one) { return sum + one.second; }),
      99);
  hs::vector<hs::string> names(ages.size());
  hs::transform(ages.begin(), ages.end(), names.begin(),
                [](const auto &one) { return one.first; });
  CHECK(names[0] == "Ann" && names[2] == "Zoe");
}

// Each element is an array, which nobody can copy. In a constant Visual Studio
// takes the name of the first row for the whole table, and (&r)[0] is that row
// for every compiler, see docs/not-constexpr.md.
CONSTEXPR_TEST(algorithm, works_with_tables) {
  using row = const int (&)[2];
  const int table[3][2] = {{1, 10}, {3, 30}, {5, 50}};
  const auto *const end = table + 3;
  const auto key = [](row r) { return (&r)[0][0]; };
  const auto value = [](row r) { return (&r)[0][1]; };
  const auto is_less = [&](row a, row b) { return key(a) < key(b); };
  CHECK(hs::is_sorted(table, end, is_less));
  CHECK(hs::max_element(table, end, is_less) == table + 2);
  CHECK(hs::find_if(table, end, [&](row r) { return value(r) == 30; }) ==
        table + 1);
  CHECK_EQ(hs::count_if(table, end, [&](row r) { return key(r) > 1; }), 2);
  CHECK(hs::lower_bound(table, end, 2, [&](row r, int wanted) {
          return key(r) < wanted;
        }) == table + 1);
  int sum = 0;
  hs::for_each(table, end, [&](row r) { sum += value(r); });
  CHECK_EQ(sum, 90);
  CHECK_EQ(hs::accumulate(table, end, 0,
                          [&](int before, row r) { return before + key(r); }),
           9);
}

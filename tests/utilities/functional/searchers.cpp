// The three objects that search() takes.
#include "check.hpp"
#include "same.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/functional.hpp>
#include <headstart/string_view.hpp>

#include <string>

namespace hs = headstart;

namespace {
/// Where each of them finds a word, or -1 if they don't agree.
constexpr int place_of(hs::string_view word, hs::string_view text) {
  const hs::default_searcher a(word.begin(), word.end());
  const hs::boyer_moore_searcher b(word.begin(), word.end());
  const hs::boyer_moore_horspool_searcher c(word.begin(), word.end());
  const char *const first = text.begin();
  const char *const last = text.end();
  const char *const place = hs::search(first, last, a);
  const bool same = hs::search(first, last, b) == place &&
                    hs::search(first, last, c) == place &&
                    a(first, last) == b(first, last);
  return same ? static_cast<int>(place - first) : -1;
}
struct any_case {
  static constexpr int small(char c) { return c >= 'a' ? c - 32 : c; }
  constexpr bool operator()(char a, char b) const {
    return small(a) == small(b);
  }
  constexpr hs::size_t operator()(char c) const {
    return static_cast<hs::size_t>(small(c));
  }
};
} // namespace

CONSTEXPR_TEST(functional, searchers_find_a_word) {
  CHECK_EQ(place_of("needle", "a needle in a haystack"), 2);
  CHECK_EQ(place_of("a", "bba"), 2);
  CHECK_EQ(place_of("ab", "aaab"), 2);
  CHECK_EQ(place_of("", "text"), 0);
  CHECK_EQ(place_of("longer", "text"), 4);
  CHECK_EQ(place_of("x", ""), 0);
}

CONSTEXPR_TEST(functional, searchers_take_other_functions) {
  const hs::string_view word = "NEEDLE";
  const hs::string_view text = "no Needle";
  const hs::boyer_moore_searcher find(word.begin(), word.end(), any_case(),
                                      any_case());
  const auto found = find(text.begin(), text.end());
  CHECK(found.first == text.begin() + 3 && found.second == text.end());
}

TEST(functional, searchers_find_what_std_finds) {
  same::random roll(7);
  for (int round = 0; round < 20000; ++round) {
    std::string text;
    std::string word;
    const unsigned letters = 1 + roll.below(4);
    for (unsigned i = roll.below(60); i != 0; --i) {
      text += static_cast<char>('a' + roll.below(letters));
    }
    for (unsigned i = roll.below(6); i != 0; --i) {
      word += static_cast<char>('a' + roll.below(letters));
    }
    const std::size_t place = text.find(word);
    CHECK_EQ(
        place_of({word.data(), word.size()}, {text.data(), text.size()}),
        static_cast<int>(place == std::string::npos ? text.size() : place));
  }
}

// The search for a few characters, compared with std. In a long text it looks
// at 16 characters at once, if the set is made of few enough runs.

#include "check.hpp"
#include "same.hpp"

#include <headstart/string_view.hpp>

#include <string>
#include <string_view>

namespace hs = headstart;

namespace {

/// Asks for a set in both libraries, from the front and from the back.
void compare_with_std(const std::string &text, const std::string &set,
                      std::size_t from) {
  const std::string_view theirs(text);
  const hs::string_view ours(text.data(), text.size());
  const hs::string_view chars(set.data(), set.size());
  CHECK_EQ(ours.find_first_of(chars, from), theirs.find_first_of(set, from));
  CHECK_EQ(ours.find_first_not_of(chars, from),
           theirs.find_first_not_of(set, from));
  CHECK_EQ(ours.find_last_of(chars, from), theirs.find_last_of(set, from));
  CHECK_EQ(ours.find_last_not_of(chars, from),
           theirs.find_last_not_of(set, from));
}

std::string some_letters(same::random &roll, std::size_t size, unsigned from,
                         unsigned kinds) {
  std::string text(size, ' ');
  for (char &c : text) {
    c = static_cast<char>(from + roll.below(kinds));
  }
  return text;
}

} // namespace

TEST(string_view, finds_the_only_letter_of_a_set) {
  for (const std::size_t size : {1U, 64U, 128U, 129U, 145U, 200U}) {
    for (std::size_t at = 0; at < size; ++at) {
      std::string text(size, 'm');
      text[at] = 'y';
      compare_with_std(text, "xyz", 0);
      compare_with_std(text, "klmno", 0);
      compare_with_std(text,
                       "\x80\xff"
                       "Ay",
                       at / 2);
    }
  }
}

TEST(string_view, finds_what_std_finds_in_sets_of_any_shape) {
  same::random roll(1);
  for (int round = 0; round < 4000; ++round) {
    const auto size = std::size_t{roll.below(400)};
    const auto count = std::size_t{roll.below(40)};
    const unsigned kinds = 1 + roll.below(60);
    const unsigned from = roll.below(256);
    // Letters that are rare in the text, so that a search takes long.
    const std::string text = some_letters(roll, size, from, kinds);
    const std::string set = some_letters(roll, count, from + kinds - 1, 200);
    compare_with_std(text, set, roll.below(100));
    compare_with_std(set + text, text, 0);
  }
}

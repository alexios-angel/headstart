#include "check.hpp"

#include <headstart/compare.hpp>
#include <headstart/functional.hpp>
#include <headstart/stdexcept.hpp>
#include <headstart/string.hpp>

namespace hs = headstart;
using namespace hs::literals;

CONSTEXPR_20_TEST(string, shows_its_characters) {
  hs::string text = "abc";
  text[1] = 'B';
  text.at(2) = 'C';
  text.front() = 'A';
  CHECK(text == "ABC");
  text.back() = '3';
  *text.begin() = '1';
  *(text.end() - 2) = '2';
  CHECK(text == "123");
  *text.rbegin() = 'c';
  text.data()[0] = 'a';
  CHECK(text == "a2c");
  const hs::string &same = text;
  CHECK_EQ(same.front(), 'a');
  CHECK_EQ(same.back(), 'c');
  CHECK_EQ(same.at(1), '2');
  CHECK_EQ(same[3], '\0'); // The 0 is there, too.
  CHECK_EQ(*same.rbegin(), 'c');
  CHECK(same.rend() - same.rbegin() == 3);
  CHECK(same.cend() - same.cbegin() == 3);
  hs::string backwards;
  for (char &c : text) {
    backwards.insert(backwards.begin(), c);
  }
  CHECK(backwards == "c2a");
}

CONSTEXPR_20_TEST(string, answers_like_a_view) {
  const hs::string text = "one two one two";
  CHECK_EQ(text.find("two"s), 4U);
  CHECK_EQ(text.rfind("one"sv), 8U);
  CHECK_EQ(text.find_first_of("tw"), 4U);
  CHECK(text.starts_with("one"));
  CHECK(text.ends_with('o'));
  CHECK(text.contains("two o"s));
  CHECK_EQ(text.compare("one"), 1);
  CHECK(text.compare(4, 3, "two"s) == 0);
  CHECK(text.substr(4, 3) == "two");
  CHECK(text.subview(4, 3) == "two");
  char copy[4] = {};
  CHECK_EQ(text.copy(copy, 3, 4), 3U);
  CHECK(copy == text.subview(4, 3));
  const hs::string_view view = text;
  CHECK(view.data() == text.data());
  CHECK(hs::string(text).substr(4, 3) == "two");
}

CONSTEXPR_20_TEST(string, is_ordered_like_a_dictionary) {
  const hs::string small = "abc";
  const hs::string large = "abd";
  CHECK(small == small);
  CHECK(small != large);
  CHECK(small < large);
  CHECK(small <= large);
  CHECK(large > small);
  CHECK(large >= small);
  CHECK(small == "abc");
  CHECK("abc" == small);
  CHECK(small < "abd");
  CHECK("abb" < small);
  CHECK(small == "abc"sv);
  CHECK("abd"sv > small);
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
  CHECK((small <=> large) < 0);
  CHECK((small <=> "abb") > 0);
  CHECK(("abb" <=> small) < 0);
#endif
}

CONSTEXPR_20_TEST(string, has_the_hash_of_its_text) {
  const hs::string text = "a text that isn't in the string itself";
  CHECK_EQ(hs::hash<hs::string>()(text),
           hs::hash<hs::string_view>()(hs::string_view(text)));
  CHECK(hs::hash<hs::string>()(text) != hs::hash<hs::string>()("other"));
}

#if HEADSTART_EXCEPTIONS
// It only runs, because an exception in a constant is an error.
TEST(string, refuses_places_behind_its_end) {
  hs::string text = "abc";
  int thrown = 0;
  const auto refuses = [&](auto action) {
    try {
      action();
    } catch (const hs::out_of_range &) {
      ++thrown;
    }
  };
  refuses([&] { text.at(3) = 'x'; });
  refuses([&] { text.erase(4); });
  refuses([&] { text.insert(4, "x"); });
  refuses([&] { text.replace(4, 0, "x"); });
  refuses([&] { text.append("x", 2, 1); });
  refuses([&] { text = text.substr(4); });
  refuses([&] { text = hs::string(text, 4); });
  CHECK_EQ(thrown, 7);
  CHECK(text == "abc");
}
TEST(string, refuses_what_no_memory_can_hold) {
  hs::string text = "abc";
  int thrown = 0;
  const auto refuses = [&](auto action) {
    try {
      action();
    } catch (const hs::length_error &) {
      ++thrown;
    }
  };
  refuses([&] { text.reserve(text.max_size() + 1); });
  refuses([&] { text.resize(text.max_size() + 1); });
  refuses([&] { text.append(text.max_size(), 'x'); });
  refuses([&] { text.insert(1, text.max_size() - 2, 'x'); });
  refuses([&] { text = hs::string(hs::string::npos, 'x'); });
  CHECK_EQ(thrown, 5);
  CHECK(text == "abc");
}
#endif

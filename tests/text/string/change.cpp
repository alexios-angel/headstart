#include "check.hpp"

#include <headstart/string.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;
using namespace hs::literals;

CONSTEXPR_20_TEST(string, grows_at_its_end) {
  hs::string text;
  for (int i = 0; i < 100; ++i) {
    text.push_back(static_cast<char>('a' + (i % 26)));
    CHECK_EQ(text.size(), static_cast<hs::size_t>(i) + 1);
    CHECK_EQ(text.c_str()[text.size()], '\0');
  }
  for (hs::size_t i = 0; i < 100; ++i) {
    CHECK_EQ(text[i], static_cast<char>('a' + (i % 26)));
  }
  text.pop_back();
  CHECK_EQ(text.size(), 99U);
  CHECK_EQ(text.c_str()[99], '\0');
}

CONSTEXPR_20_TEST(string, appends) {
  hs::string text = "a";
  text += "b";
  text += 'c';
  text += "de"sv;
  text += {'f', 'g'};
  text += "hi"s;
  CHECK(text == "abcdefghi");
  text.append("jk").append("lmn", 2).append("xnopq", 1, 2).append(2, '!');
  text.append({'?'}).append("rs"s).append("xxt"sv, 2);
  CHECK(text == "abcdefghijklmno!!?rst");
  const hs::vector<int> codes{65, 66};
  text.append(codes.begin(), codes.end()).append_range(codes);
  CHECK(text == "abcdefghijklmno!!?rstABAB");
  text.append(text.begin(), text.begin() + 2);
  CHECK(text == "abcdefghijklmno!!?rstABABab");
}

CONSTEXPR_20_TEST(string, inserts) {
  hs::string text = "ad";
  text.insert(1, "c").insert(1, 1, 'b').insert(4, "gxx", 1);
  CHECK(text == "abcdg");
  text.insert(4, "xefx"sv, 1, 2).insert(0, ">"s);
  CHECK(text == ">abcdefg");
  // The place that a function gives, as a number.
  const auto number = [&](auto at) { return at - text.begin(); };
  CHECK_EQ(number(text.insert(text.begin(), '<')), 0);
  CHECK_EQ(number(text.insert(text.end(), 2, '.')), 9);
  CHECK_EQ(number(text.insert(text.begin() + 1, {'1', '2'})), 1);
  CHECK(text == "<12>abcdefg..");
  const hs::vector<int> codes{65, 66};
  CHECK_EQ(number(text.insert(text.end(), codes.begin(), codes.end())), 13);
  CHECK_EQ(number(text.insert_range(text.begin(), codes)), 0);
  CHECK_EQ(number(text.insert(text.begin(), codes.begin(), codes.begin())), 0);
  CHECK(text == "AB<12>abcdefg..AB");
  text.insert(0, 1, '-');
  CHECK_EQ(text.front(), '-');
}

CONSTEXPR_20_TEST(string, erases) {
  hs::string text = "0123456789";
  text.erase(8);
  CHECK(text == "01234567");
  text.erase(2, 3);
  CHECK(text == "01567");
  const auto number = [&](auto at) { return at - text.begin(); };
  CHECK_EQ(number(text.erase(text.begin())), 0);
  CHECK_EQ(number(text.erase(text.begin() + 1, text.begin() + 3)), 1);
  CHECK(text == "17");
  CHECK_EQ(number(text.erase(text.end(), text.end())), 2);
  text.erase();
  CHECK(text.empty());
  text = "banana";
  CHECK_EQ(erase(text, 'a'), 3U);
  CHECK(text == "bnn");
  CHECK_EQ(erase_if(text, [](char c) { return c == 'n'; }), 2U);
  CHECK(text == "b");
}

CONSTEXPR_20_TEST(string, replaces) {
  hs::string text = "one two three";
  text.replace(4, 3, "2");
  CHECK(text == "one 2 three");
  text.replace(0, 3, "first of all");
  CHECK(text == "first of all 2 three");
  text.replace(0, 12, "xonex", 1, 3).replace(4, 1, "two"s);
  CHECK(text == "one two three");
  text.replace(8, hs::string::npos, 2, '3').replace(0, 0, "x").erase(0, 1);
  CHECK(text == "one two 33");
  text.replace(text.begin(), text.begin() + 3, "1");
  text.replace(text.begin() + 2, text.begin() + 5, "2x", 1);
  text.replace(text.end() - 2, text.end(), 1, '3');
  CHECK(text == "1 2 3");
  text.replace(text.begin(), text.begin() + 1, {'o', 'n', 'e'});
  text.replace(text.end(), text.end(), "!"s);
  const hs::vector<int> codes{65, 66};
  text.replace(text.end() - 1, text.end(), codes.begin(), codes.end());
  text.replace_with_range(text.begin(), text.begin() + 3, codes);
  CHECK(text == "AB 2 3AB");
}

// Each place, each number of old and of new characters, inside and outside.
CONSTEXPR_20_TEST(string, replaces_anywhere) {
  for (hs::size_t number = 0; number < 7 * 7 * 2; ++number) {
    const hs::size_t from = number % 7;
    const hs::size_t old = number / 7 % 7;
    const hs::size_t room = number < 49 ? 0 : 40;
    hs::string text = "0123456";
    text.reserve(room);
    text.replace(from, old, "abcdefghij");
    const hs::size_t rest = from + old < 7 ? 7 - from - old : 0;
    CHECK_EQ(text.size(), from + 10 + rest);
    CHECK(hs::string_view("0123456").starts_with(text.substr(0, from)));
    CHECK(text.substr(from, 10) == "abcdefghij");
    CHECK(hs::string_view("0123456").ends_with(text.substr(from + 10)));
    CHECK_EQ(text.c_str()[text.size()], '\0');
  }
}

// The new characters may be some of the old ones, with room and without.
CONSTEXPR_20_TEST(string, takes_parts_of_itself) {
  for (const hs::size_t room : {hs::size_t{0}, hs::size_t{100}}) {
    hs::string text = "0123456789";
    text.reserve(room);
    text.append(text);
    CHECK(text == "01234567890123456789");
    text.erase(10).insert(2, text);
    CHECK(text == "01012345678923456789");
    text.erase(10).replace(1, 3, text.c_str() + 2);
    CHECK(text == "001234567456767"s.substr(0, 1) + text.substr(1));
    text = "0123456789";
    text.replace(1, 3, text.c_str() + 5);
    CHECK(text == "056789456789");
    text.assign(text, 1, 4);
    CHECK(text == "5678");
    text.insert(1, text.data() + 1, 2);
    CHECK(text == "567678");
    text.insert(text.begin(), text.begin() + 2, text.end());
    CHECK(text == "7678567678");
    text.assign(text.begin() + 1, text.begin() + 3);
    CHECK(text == "67");
  }
}

CONSTEXPR_20_TEST(string, changes_its_size) {
  hs::string text = "abc";
  text.resize(5, 'x');
  CHECK(text == "abcxx");
  text.resize(2);
  CHECK(text == "ab");
  CHECK_EQ(text.c_str()[2], '\0');
  text.resize(3);
  CHECK_EQ(text[2], '\0');
  text.resize(100, '-');
  CHECK_EQ(text[99], '-');
  CHECK(text.capacity() >= 100);
  text.clear();
  CHECK(text.empty());
  CHECK_EQ(text.c_str()[0], '\0');
}

CONSTEXPR_20_TEST(string, reserves) {
  hs::string text = "abc";
  text.reserve(10);
  CHECK_EQ(text.capacity(), 15U);
  text.reserve(100);
  CHECK(text.capacity() >= 100);
  CHECK(text == "abc");
  const char *const place = text.data();
  text.append(97, 'x');
  CHECK(text.data() == place);
  text.resize(20);
  text.shrink_to_fit();
  CHECK(text.capacity() < 100);
  CHECK(text == "abcxxxxxxxxxxxxxxxxx");
  text.resize(3);
  text.shrink_to_fit(); // The characters come back into the string.
  CHECK_EQ(text.capacity(), 15U);
  CHECK(text == "abc");
}

CONSTEXPR_20_TEST(string, lets_a_function_write) {
  hs::string text = "ab";
  text.resize_and_overwrite(30, [](char *to, hs::size_t size) {
    CHECK_EQ(size, 30U);
    CHECK_EQ(to[1], 'b');
    for (hs::size_t i = 2; i < 20; ++i) {
      to[i] = '+';
    }
    return 20;
  });
  CHECK(text == "ab++++++++++++++++++");
  CHECK_EQ(text.c_str()[20], '\0');
}

CONSTEXPR_20_TEST(string, is_joined) {
  const hs::string a = "one";
  const hs::string b = "two";
  CHECK(a + b == "onetwo");
  CHECK(a + "!" == "one!");
  CHECK("!" + a == "!one");
  CHECK(a + '!' == "one!");
  CHECK('!' + a == "!one");
  CHECK(a + "!"sv == "one!");
  CHECK("!"sv + a == "!one");
  CHECK(a + "s"s == "ones");
  CHECK("s"s + a == "sone");
  CHECK("a"s + "b"s == "ab");
  CHECK("a"s + "b" + 'c' + "d"sv == "abcd");
  CHECK("a" + "b"s == "ab");
  CHECK('a' + "b"s == "ab");
  CHECK("a"sv + "b"s == "ab");
  // A string that nobody else uses is made longer, without a new block.
  hs::string source = "a text that isn't in the string itself";
  source.reserve(100);
  const char *const place = source.data();
  const hs::string sum = static_cast<hs::string &&>(source) + a + "!" + '!';
  CHECK(sum.data() == place);
}

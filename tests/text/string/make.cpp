#include "check.hpp"

#include <headstart/string.hpp>
#include <headstart/type_traits.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;
using namespace hs::literals;

namespace {
constexpr const char *letters = "abcdefghijklmnopqrstuvwxyz";
} // namespace

CONSTEXPR_20_TEST(string, is_made_of_nothing) {
  const hs::string none;
  CHECK(none.empty());
  CHECK_EQ(none.size(), 0U);
  CHECK_EQ(none.c_str()[0], '\0');
  CHECK(none == "");
  CHECK(none.capacity() >= 15);
}

CONSTEXPR_20_TEST(string, is_made_of_characters) {
  CHECK(hs::string("abc") == "abc");
  CHECK(hs::string("abc", 2) == "ab");
  CHECK(hs::string(3, 'x') == "xxx");
  CHECK_EQ(hs::string(40, 'x').size(), 40U);
  CHECK_EQ(hs::string(40, 'x')[39], 'x');
  CHECK(hs::string({'o', 'n', 'e'}) == "one");
  CHECK_EQ(hs::string("a\0b", 3).size(), 3U);
  // All sizes near the largest one that needs no memory.
  for (hs::size_t size = 0; size <= 26; ++size) {
    const hs::string text(letters, size);
    CHECK_EQ(text.size(), size);
    CHECK_EQ(text.c_str()[size], '\0');
    CHECK(text == hs::string_view(letters, size));
    CHECK(text.capacity() >= size);
  }
}

CONSTEXPR_20_TEST(string, is_made_of_other_texts) {
  const hs::string all = letters;
  CHECK(hs::string(all) == letters);
  CHECK(hs::string(all, 23) == "xyz");
  CHECK(hs::string(all, 23, 1) == "x");
  CHECK(hs::string("abcdef"sv, 1, 3) == "bcd");
  CHECK(hs::string("abc"sv) == "abc");
  CHECK(hs::string(letters, letters + 5) == "abcde");
  CHECK(hs::string(all.begin(), all.end()) == all);
  CHECK(hs::string(all.rbegin(), all.rbegin() + 3) == "zyx");
  CHECK(hs::string(hs::from_range, "one"sv) == "one");
  const hs::vector<int> codes{65, 66, 67};
  CHECK(hs::string(codes.begin(), codes.end()) == "ABC");
  CHECK(hs::string(hs::from_range, codes) == "ABC");
}

CONSTEXPR_20_TEST(string, moves_without_a_copy) {
  hs::string source = letters;
  const char *const place = source.data();
  hs::string taken = static_cast<hs::string &&>(source);
  CHECK(taken.data() == place);
  CHECK(taken == letters);
  CHECK(source.empty()); // NOLINT(bugprone-use-after-move): it says so.
  CHECK_EQ(source.c_str()[0], '\0');

  source = letters;
  const char *const other_place = source.data();
  const hs::string part(static_cast<hs::string &&>(source), 23);
  CHECK(part.data() == other_place);
  CHECK(part == "xyz");
  CHECK(hs::string("a"s, 0, 1).substr(1).empty());

  hs::string small = "abc";
  taken = static_cast<hs::string &&>(small);
  CHECK(taken == "abc");
  CHECK(small.empty()); // NOLINT(bugprone-use-after-move)
}

namespace {
struct named {
  int before;
  hs::string name;
};
HEADSTART_CONSTEXPR20 named make_named(const char *name) {
  return {1, hs::string(name)};
}
} // namespace

// In a constant, GCC gives what a function returns another address than its
// constructor saw.
CONSTEXPR_20_TEST(string, is_returned_inside_of_another_object) {
  named a = make_named("short");
  a.name += "er";
  CHECK(a.name == "shorter");
  named b = make_named("a text that is too long to stay inside");
  b.name += "!";
  CHECK(b.name == "a text that is too long to stay inside!");
  a = make_named("other");
  CHECK(a.name == "other");
}
CONSTEXPR_20_TEST(string, is_assigned) {
  const hs::string all = letters;
  hs::string text = "abc";
  text = all;
  CHECK(text == letters);
  text = "short";
  CHECK(text == "short");
  CHECK_EQ(text.c_str()[5], '\0');
  text = 'x';
  CHECK(text == "x");
  text = "view"sv;
  CHECK(text == "view");
  text = {'o', 'n', 'e'};
  CHECK(text == "one");
  const hs::string &same = text;
  text = same;
  CHECK(text == "one");
  text = {"three", 2};
  CHECK(text == "th");
  text.assign({"three", 4});
  CHECK(text == "thre");
  text = {};
  CHECK(text.empty());
  // A part of itself is a valid source.
  text = all;
  text = text.c_str() + 23;
  CHECK(text == "xyz");
  text = text[1];
  CHECK(text == "y");
}

CONSTEXPR_20_TEST(string, changes_places) {
  for (const bool is_first_long : {false, true}) {
    for (const bool is_second_long : {false, true}) {
      const hs::string_view one = is_first_long ? letters : "one";
      const hs::string_view two = is_second_long ? "a second long text" : "two";
      hs::string a(one);
      hs::string b(two);
      a.swap(b);
      CHECK(a == two);
      CHECK(b == one);
      swap(a, b);
      CHECK(a == one);
      CHECK(b == two);
    }
  }
}

CONSTEXPR_20_TEST(string, has_literals) {
  static_assert(hs::is_same_v<decltype("a"s), hs::string>);
  static_assert(hs::is_same_v<decltype(L"a"s), hs::wstring>);
  static_assert(hs::is_same_v<decltype(u"a"s), hs::u16string>);
  static_assert(hs::is_same_v<decltype(U"a"s), hs::u32string>);
  static_assert(hs::is_same_v<decltype(U"a"sv), hs::u32string_view>);
#ifdef __cpp_char8_t
  static_assert(hs::is_same_v<decltype(u8"a"s), hs::u8string>);
  static_assert(hs::is_same_v<decltype(u8"a"sv), hs::u8string_view>);
#endif
  CHECK_EQ("a\0b"s.size(), 3U);
  CHECK_EQ("a\0b"sv.size(), 3U);
}

CONSTEXPR_20_TEST(string, finds_its_own_type) {
  const hs::vector<char> row{'a'};
  static_assert(hs::is_same_v<decltype(hs::basic_string("a")), hs::string>);
  static_assert(hs::is_same_v<decltype(hs::basic_string(u"a")), hs::u16string>);
  static_assert(hs::is_same_v<decltype(hs::basic_string("a"sv)), hs::string>);
  static_assert(
      hs::is_same_v<decltype(hs::basic_string(row.begin(), row.end())),
                    hs::string>);
  static_assert(hs::is_same_v<decltype(hs::basic_string(hs::from_range, row)),
                              hs::string>);
  static_assert(
      hs::is_same_v<decltype(hs::basic_string_view(row.data(), row.size())),
                    hs::string_view>);
}

// Nothing points into a string, so a vector of them grows with one copy of all
// its bytes.
CONSTEXPR_20_TEST(string, lives_in_a_vector) {
  static_assert(sizeof(hs::string) == 16 + sizeof(hs::size_t));
  hs::vector<hs::string> all;
  for (hs::size_t i = 0; i < 26; ++i) {
    all.emplace_back(letters, i);
  }
  for (hs::size_t i = 0; i < 26; ++i) {
    CHECK(all[i] == hs::string_view(letters, i));
  }
}

// Each type of characters has room for another number of them in the string.
template <class Char> HEADSTART_CONSTEXPR20 void check_characters() {
  hs::basic_string<Char> text;
  for (unsigned i = 0; i < 40; ++i) {
    text += static_cast<Char>('a' + (i % 26));
    CHECK_EQ(text.size(), i + 1);
    CHECK(text.c_str()[i + 1] == Char());
  }
  for (unsigned i = 0; i < 40; ++i) {
    CHECK(text[i] == static_cast<Char>('a' + (i % 26)));
  }
  CHECK_EQ(text.find(static_cast<Char>('c')), 2U);
  text.erase(1, 38);
  CHECK_EQ(text.size(), 2U);
  CHECK(text[1] == static_cast<Char>('n'));
  text.shrink_to_fit();
  CHECK(text == hs::basic_string<Char>({Char('a'), Char('n')}));
}
CONSTEXPR_20_TEST(string, takes_all_kinds_of_characters) {
  check_characters<char>();
  check_characters<wchar_t>();
#ifdef __cpp_char8_t
  check_characters<char8_t>();
#endif
  check_characters<char16_t>();
  check_characters<char32_t>();
}

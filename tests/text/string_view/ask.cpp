#include "check.hpp"

#include <headstart/compare.hpp>
#include <headstart/string_view.hpp>

namespace hs = headstart;

CONSTEXPR_TEST(string_view, knows_its_text) {
  const hs::string_view none;
  CHECK(none.empty());
  CHECK(none.data() == nullptr);
  CHECK(none == "");
  const hs::string_view text = "Ada Lovelace";
  CHECK_EQ(text.size(), 12U);
  CHECK_EQ(text.length(), 12U);
  CHECK_EQ(text.front(), 'A');
  CHECK_EQ(text.back(), 'e');
  CHECK_EQ(text[4], 'L');
  CHECK_EQ(text.at(5), 'o');
  CHECK_EQ(*text.rbegin(), 'e');
  CHECK(text.substr(4) == "Lovelace");
  CHECK(text.substr(4, 4) == "Love");
  CHECK(text.substr(12).empty());
}

CONSTEXPR_TEST(string_view, becomes_shorter) {
  hs::string_view text = "[one]";
  text.remove_prefix(1);
  text.remove_suffix(1);
  CHECK(text == "one");
  hs::string_view other = "two";
  text.swap(other);
  CHECK(text == "two");
  CHECK(other == "one");
}

CONSTEXPR_TEST(string_view, finds) {
  const hs::string_view text = "one two one two";
  constexpr hs::size_t none = hs::string_view::npos;
  CHECK_EQ(text.find("two"), 4U);
  CHECK_EQ(text.find("two", 5), 12U);
  CHECK_EQ(text.find("two", 13), none);
  CHECK_EQ(text.find("", 15), 15U);
  CHECK_EQ(text.find("", 16), none);
  CHECK_EQ(text.find('t', 5), 12U);
  CHECK_EQ(text.find('x'), none);
  CHECK_EQ(text.rfind("one"), 8U);
  CHECK_EQ(text.rfind("one", 7), 0U);
  CHECK_EQ(text.rfind('w'), 13U);
  CHECK_EQ(text.rfind("three"), none);
  CHECK_EQ(text.find_first_of("wt"), 4U);
  CHECK_EQ(text.find_last_of("en"), 10U);
  CHECK_EQ(text.find_first_not_of("eno"), 3U);
  CHECK_EQ(text.find_last_not_of("otw"), 11U);
  CHECK_EQ(text.find_first_not_of("eno tw"), none);
  CHECK(text.starts_with("one "));
  CHECK(!text.starts_with("two"));
  CHECK(text.ends_with('o'));
  CHECK(text.ends_with(" two"));
  CHECK(text.contains("e t"));
  CHECK(!text.contains('x'));
}

CONSTEXPR_TEST(string_view, is_ordered_like_a_dictionary) {
  const hs::string_view small = "abc";
  CHECK(small < "abd");
  CHECK(small < "abcd");
  CHECK("ab" < small);
  CHECK(small <= "abc");
  CHECK(small != "abcd");
  CHECK(hs::string_view("\xff") > "a"); // A char counts as if without a sign.
  CHECK_EQ(small.compare("abc"), 0);
  CHECK(small.compare(1, 2, "bd") < 0);
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
  CHECK((small <=> "abd") < 0);
#endif
}

CONSTEXPR_TEST(string_view, takes_all_kinds_of_characters) {
  CHECK_EQ(hs::u16string_view(u"one").find(u'e'), 2U);
  CHECK(hs::u32string_view(U"one") < U"two");
  CHECK_EQ(hs::wstring_view(L"one two").rfind(L"o"), 6U);
}

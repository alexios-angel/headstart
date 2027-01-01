#include "check.hpp"
#include "say.hpp"

CONSTEXPR_TEST(format, text_in_quotes) {
  CHECK_EQ(say::with("{:?}", "hello"), "\"hello\"");
  CHECK_EQ(say::with("{:?}", ""), "\"\"");
  CHECK_EQ(say::with("{:?}", "a\tb\nc\rd\"e\\f'g"), R"("a\tb\nc\rd\"e\\f'g")");
}

CONSTEXPR_TEST(format, character_in_quotes) {
  CHECK_EQ(say::with("{:?} {:?} {:?}", 'a', '\'', '"'), R"('a' '\'' '"')");
  CHECK_EQ(say::with("{:?} {:?}", '\n', '\0'), R"('\n' '\u{0}')");
  CHECK_EQ(say::with("{:?}", '\xff'), R"('\x{ff}')");
}

CONSTEXPR_TEST(format, characters_that_nobody_can_see) {
  // Controls, a space that isn't the usual one, and what has no meaning yet.
  CHECK_EQ(say::with("{:?}", hs::string_view("\0\x1b\x7f", 3)),
           R"("\u{0}\u{1b}\u{7f}")");
  CHECK_EQ(say::with("{:?}", "\xc2\xa0\xe2\x80\xa8"), R"("\u{a0}\u{2028}")");
  CHECK_EQ(say::with("{:?}", "\xee\x80\x80\xf4\x8f\xbf\xbf"),
           R"("\u{e000}\u{10ffff}")");
  CHECK_EQ(say::with("{:?}", "\xc3\xa4\xe2\x82\xac"),
           "\"\xc3\xa4\xe2\x82\xac\"");
}

CONSTEXPR_TEST(format, accent_without_a_letter) {
  CHECK_EQ(say::with("{:?}", "e\xcc\x81"), "\"e\xcc\x81\"");
  CHECK_EQ(say::with("{:?}", "\xcc\x81"), R"("\u{301}")");
  CHECK_EQ(say::with("{:?}", "\n\xcc\x81\xcc\x81"), R"("\n\u{301}\u{301}")");
  CHECK_EQ(say::with("{:?}", "e\xcc\x81\xcc\x81"), "\"e\xcc\x81\xcc\x81\"");
}

CONSTEXPR_TEST(format, broken_characters) {
  CHECK_EQ(say::with("{:?}", "\xc3("), R"("\x{c3}(")");
  CHECK_EQ(say::with("{:?}", "\xf0\x9f\x98"), R"("\x{f0}\x{9f}\x{98}")");
  CHECK_EQ(say::with("{:?}", "\xed\xa0\x80"), R"("\x{ed}\x{a0}\x{80}")");
  CHECK_EQ(say::with("{:?}", "a\xcc\x81\x80\xcc\x81"),
           "\"a\xcc\x81\\x{80}\\u{301}\"");
}

CONSTEXPR_TEST(format, escaped_text_in_a_field) {
  CHECK_EQ(say::with("{:8?}|{:>8?}|{:*^8?}", "ab", "ab", "ab"),
           R"("ab"    |    "ab"|**"ab"**)");
  CHECK_EQ(say::with("{:6?}|{:>6?}", 'a', '\n'), "'a'   |  '\\n'");
  CHECK_EQ(say::with("{:.3?}|{:.1?}|{:.0?}|", "abc", "abc", "abc"),
           "\"ab|\"||");
  CHECK_EQ(say::with("{:.2?}|{:.4?}", "\n", "\n"), "\"\\|\"\\n\"");
  CHECK_EQ(say::with("{:5.3?}|", "\xe4\xb8\xad\xe4\xb8\xad"),
           "\"\xe4\xb8\xad  |");
  CHECK_EQ(say::with("{:5?}|{:.2?}|", "e\xcc\x81", "e\xcc\x81x"),
           "\"e\xcc\x81\"  |\"e\xcc\x81|");
}

CONSTEXPR_TEST(format, wide_escapes) {
  CHECK_EQ(say::wide(L"{:?} {:?}", L"a\n\u2028", L'\u00e4'),
           L"\"a\\n\\u{2028}\" '\u00e4'");
}

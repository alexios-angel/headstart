// The traits themselves: some compilers never ask them, because they compare
// whole texts at once.
#include "check.hpp"

#include <headstart/string_view.hpp>

namespace hs = headstart;

template <class Char> constexpr void check_traits() {
  using traits = hs::char_traits<Char>;
  constexpr Char a = 'a';
  constexpr Char b = 'b';
  constexpr Char row[] = {a, b, a, Char()};
  CHECK(traits::eq(a, a) && !traits::eq(a, b));
  CHECK(traits::lt(a, b) && !traits::lt(b, a));
  CHECK_EQ(traits::length(row), 3U);
  CHECK(traits::compare(row, row + 2, 1) == 0);
  CHECK(traits::compare(row, row + 1, 2) < 0);
  CHECK(traits::compare(row + 1, row, 2) > 0);
  CHECK(traits::find(row, 3, b) == row + 1);
  CHECK(traits::find(row, 1, b) == nullptr);
  CHECK(traits::to_char_type(traits::to_int_type(b)) == b);
  CHECK(!traits::eq_int_type(traits::to_int_type(b), traits::eof()));
  CHECK(!traits::eq_int_type(traits::not_eof(traits::eof()), traits::eof()));
  CHECK(traits::eq_int_type(traits::not_eof(traits::to_int_type(b)),
                            traits::to_int_type(b)));
  Char text[] = {a, b, a, b, b, b};
  traits::move(text + 1, text, 4); // to the back
  CHECK(traits::compare(text, row, 1) == 0 && text[1] == a && text[2] == b);
  CHECK(text[3] == a && text[4] == b);
  traits::move(text, text + 1, 4); // to the front
  CHECK(text[0] == a && text[1] == b && text[2] == a && text[3] == b);
  traits::copy(text + 3, text, 3);
  CHECK(text[3] == a && text[4] == b && text[5] == a);
  traits::assign(text, 2, b);
  CHECK(text[0] == b && text[1] == b && text[2] == a);
  traits::assign(text[0], a);
  CHECK(text[0] == a);
}
CONSTEXPR_TEST(char_traits, know_their_characters) {
  check_traits<char>();
  check_traits<wchar_t>();
#ifdef __cpp_char8_t
  check_traits<char8_t>();
#endif
  check_traits<char16_t>();
  check_traits<char32_t>();
}

CONSTEXPR_TEST(char_traits, count_a_char_without_a_sign) {
  using traits = hs::char_traits<char>;
  CHECK(traits::lt('a', '\xff'));
  CHECK_EQ(traits::to_int_type('\xff'), 255);
  CHECK(traits::compare("\xff", "a", 1) > 0);
  const hs::string_view text = "a\x81z";
  CHECK_EQ(text.find_first_of("\x81"), 1U);
  CHECK_EQ(text.find_first_of("\x01"), hs::string_view::npos);
  CHECK_EQ(text.find_first_not_of("az"), 1U);
}

#include "check.hpp"
#include "say.hpp"

CONSTEXPR_TEST(format, wide_text) {
  CHECK_EQ(say::wide(L"{{{}}}", 42), L"{42}");
  CHECK_EQ(say::wide(L"{} {} {}", L"literal", hs::wstring_view(L"view"), L'x'),
           L"literal view x");
  CHECK_EQ(say::wide(L"{} {} {}", true, nullptr, 1.5), L"true 0x0 1.5");
}

CONSTEXPR_TEST(format, wide_fields) {
  CHECK_EQ(say::wide(L"{:*^+8d}|{:#06x}|{:#B}", 42, 42, 5),
           L"**+42***|0x002a|0B101");
  CHECK_EQ(say::wide(L"{:\u20ac>4}|{:.2}", 1, L"abc"), L"\u20ac\u20ac\u20ac"
                                                       L"1|ab");
  CHECK_EQ(say::wide(L"{:08.2f}|{:E}|{:#g}", -1.5, 1.5, 1.0),
           L"-0001.50|1.500000E+00|1.00000");
  CHECK_EQ(say::wide(L"{0:{1}}|{0:<{1}}|", 1, 3), L"  1|1  |");
}

CONSTEXPR_TEST(format, narrow_character_in_a_wide_text) {
  CHECK_EQ(say::wide(L"{}{:c}", 'a', 'b'), L"ab");
  CHECK_EQ(say::wide(L"{:d}", 'a'), L"97");
}

CONSTEXPR_TEST(format, number_as_a_wide_character) {
  CHECK_EQ(say::wide(L"{:c}{:c}", 65, 0x20ac), L"A\u20ac");
}

CONSTEXPR_20_TEST(format, wide_string) {
  const hs::wstring text = L"abc";
  CHECK_EQ(hs::format(L"{:>5}", text), L"  abc");
  const hs::wstring wide = hs::format(L"{}{:>600}", 1, 2);
  CHECK_EQ(wide.size(), 601U);
  CHECK(wide[0] == L'1' && wide[1] == L' ');
  CHECK(wide[599] == L' ' && wide[600] == L'2');
}

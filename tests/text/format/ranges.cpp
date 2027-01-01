#include "check.hpp"
#include "say.hpp"
#include <headstart/array.hpp>
#include <headstart/forward_list.hpp>
#include <headstart/span.hpp>
#include <headstart/vector.hpp>

namespace {
constexpr hs::array<int, 3> numbers{1, 20, -3};
constexpr hs::array<hs::array<int, 2>, 2> rows{{{1, 2}, {3, 4}}};
constexpr hs::array<char, 3> letters{'a', '\n', '\''};
constexpr hs::array<hs::string_view, 2> two_words{"a\tb", "c"};
} // namespace

CONSTEXPR_TEST(format, write_ranges) {
  CHECK_EQ(say::with("{}", numbers), "[1, 20, -3]");
  CHECK_EQ(say::with("{}", hs::array<int, 0>{}), "[]");
  CHECK_EQ(say::with("{} {}", hs::span<const int>(numbers), 5),
           "[1, 20, -3] 5");
  const double in_an_array[]{0.5, 2};
  CHECK_EQ(say::with("{}", in_an_array), "[0.5, 2]");
  CHECK_EQ(say::with("{}", rows), "[[1, 2], [3, 4]]");
  CHECK_EQ(say::wide(L"{}", numbers), L"[1, 20, -3]");
}

CONSTEXPR_20_TEST(format, write_containers) {
  CHECK_EQ(say::with("{}", hs::vector<unsigned>{7, 8}), "[7, 8]");
  CHECK_EQ(say::with("{}", hs::vector<hs::string>{"x", ""}), "[\"x\", \"\"]");
  CHECK_EQ(say::with("{}", hs::forward_list<bool>{true, false}),
           "[true, false]");
  CHECK_EQ(hs::format("{}", hs::vector<int>(300, 7)).size(), 900U);
}

CONSTEXPR_TEST(format, leave_out_the_brackets_of_a_range) {
  CHECK_EQ(say::with("{:n}", numbers), "1, 20, -3");
  CHECK_EQ(say::with("{:n}", rows), "[1, 2], [3, 4]");
  CHECK_EQ(say::with("{:n:n}", rows), "1, 2, 3, 4");
  CHECK_EQ(say::with("{::n}", rows), "[1, 2, 3, 4]");
}

CONSTEXPR_TEST(format, write_each_part_as_a_field_says) {
  CHECK_EQ(say::with("{::#x}", numbers), "[0x1, 0x14, -0x3]");
  CHECK_EQ(say::with("{:n:03}", numbers), "001, 020, -03");
  CHECK_EQ(say::with("{:::+}", rows), "[[+1, +2], [+3, +4]]");
  CHECK_EQ(say::with("{::*>{}} {}", numbers, 3, 'x'), "[**1, *20, *-3] x");
  CHECK_EQ(say::with("{0::*>{2}} {1}", numbers, 'x', 3), "[**1, *20, *-3] x");
}

// Without a field of its own a part is written as a program would write it.
CONSTEXPR_TEST(format, quote_the_texts_in_a_range) {
  CHECK_EQ(say::with("{}", letters), R"(['a', '\n', '\''])");
  CHECK_EQ(say::with("{::}", letters), "[a, \n, ']");
  CHECK_EQ(say::with("{}", two_words), R"(["a\tb", "c"])");
  CHECK_EQ(say::with("{::}", two_words), "[a\tb, c]");
  CHECK_EQ(say::with("{::?}", two_words), R"(["a\tb", "c"])");
  CHECK_EQ(say::with("{::_>3}", two_words), "[a\tb, __c]");
  CHECK_EQ(say::with("{:n}", two_words), R"("a\tb", "c")");
  const hs::array<hs::array<char, 1>, 2> nested{{{'x'}, {'y'}}};
  CHECK_EQ(say::with("{} {::} {:::}", nested, nested, nested),
           "[['x'], ['y']] [['x'], ['y']] [[x], [y]]");
}

// The whole text has to be known before a field gets wider. It needs memory.
CONSTEXPR_20_TEST(format, give_a_range_a_width) {
  CHECK_EQ(say::with("{:13}|", numbers), "[1, 20, -3]  |");
  CHECK_EQ(say::with("{:>13}|", numbers), "  [1, 20, -3]|");
  CHECK_EQ(say::with("{:*^14n}|", numbers), "**1, 20, -3***|");
  CHECK_EQ(say::with("{:3}|", numbers), "[1, 20, -3]|");
  CHECK_EQ(say::with("{:*<{}:02}|", numbers, 15), "[01, 20, -3]***|");
  CHECK_EQ(say::with("{::3}|", numbers), "[  1,  20,  -3]|");
  CHECK_EQ(say::with("{:_>30::_>4}", rows), "__[[___1, ___2], [___3, ___4]]");
  CHECK_EQ(say::with("{::7}", rows), "[[1, 2] , [3, 4] ]");
  CHECK_EQ(say::with("{:>10}", hs::array<hs::string_view, 1>{"\u6f22"}),
           "    [\"\u6f22\"]");
  CHECK_EQ(hs::format("{:>1000}", hs::vector<int>(200, 7)).size(), 1000U);
  CHECK_EQ(hs::format("{:>100}", hs::vector<int>(300, 7)).size(), 900U);
  CHECK_EQ(say::wide(L"{:>13}", numbers), L"  [1, 20, -3]");
}

CONSTEXPR_TEST(format, write_letters_as_a_text) {
  CHECK_EQ(say::with("{:s}", letters), "a\n'");
  CHECK_EQ(say::with("{:s}", hs::array<char, 0>{}), "");
  CHECK_EQ(say::with("{::s}", hs::array<hs::array<char, 2>, 1>{{{'o', 'k'}}}),
           "[ok]");
}
CONSTEXPR_20_TEST(format, write_letters_as_a_text_with_a_width) {
  CHECK_EQ(say::with("{:?s}", letters), R"("a\n'")");
  CHECK_EQ(say::with("{:_>5s}|{:_<9?s}", letters, letters),
           "__a\n'|\"a\\n'\"___");
  CHECK_EQ(say::with("{:*^{}s}", letters, 6), "*a\n'**");
  const hs::array<wchar_t, 2> wide{L'a', L'\t'};
  CHECK_EQ(say::wide(L"{:s}|{:?s}|{}", wide, wide, wide),
           L"a\t|\"a\\t\"|['a', '\\t']");
  CHECK_EQ(say::wide(L"{}", letters), L"['a', '\\n', '\\'']");
}

TEST(format, refuse_what_a_range_has_not) {
  const char *const letter =
      "no argument of this type is written as its field says";
  for (const char *const text :
       {"{:d}", "{:m}", "{:s}", "{:?s}", "{:?}", "{:.3}", "{:05}", "{:+}",
        "{:nn}", "{:#}", "{:L}", "{:5x}", "{::s}", "{:::}"}) {
    CHECK_EQ(say::mistake(text, numbers), letter);
  }
  for (const char *const text : {"{:ns}", "{:s:}", "{:?s:}", "{:?}", "{:sn}",
                                 "{:m}", "{:n?s}", "{:sm}", "{:s?}"}) {
    CHECK_EQ(say::mistake(text, letters), letter);
  }
  CHECK_EQ(say::mistake("{:{<3}", numbers),
           "neither { nor a part of a character can fill a field");
  CHECK_EQ(say::mistake("{:n", numbers), "a { has no }");
  CHECK_EQ(say::mistake("{::", numbers), "a { has no }");
  CHECK_EQ(say::mistake("{:{}}", numbers, 'x'),
           "the argument for a width or a precision is no whole number");
}

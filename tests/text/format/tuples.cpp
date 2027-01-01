#include "check.hpp"
#include "say.hpp"
#include <headstart/array.hpp>
#include <headstart/tuple.hpp>
#include <headstart/utility.hpp>

namespace {
constexpr hs::pair<int, char> two{7, 'x'};
constexpr hs::tuple<int, hs::string_view, double> three{1, "a\tb", 0.5};
} // namespace

CONSTEXPR_TEST(format, write_pairs_and_tuples) {
  CHECK_EQ(say::with("{}", two), "(7, 'x')");
  CHECK_EQ(say::with("{} {}", three, 2), R"((1, "a\tb", 0.5) 2)");
  CHECK_EQ(say::with("{}", hs::tuple<>()), "()");
  CHECK_EQ(say::with("{}", hs::tuple<int>(3)), "(3)");
  CHECK_EQ(say::with("{}", hs::make_pair(two, hs::tuple<bool>(true))),
           "((7, 'x'), (true))");
  CHECK_EQ(say::with("{}", hs::array<hs::pair<int, int>, 2>{{{1, 2}, {3, 4}}}),
           "[(1, 2), (3, 4)]");
  CHECK_EQ(say::with("{}", hs::make_pair(hs::array<char, 1>{'c'}, 1)),
           "(['c'], 1)");
  CHECK_EQ(say::wide(L"{}", two), L"(7, 'x')");
}

CONSTEXPR_TEST(format, write_a_tuple_of_references) {
  int number = 5;
  const char letter = 'c';
  CHECK_EQ(say::with("{}", hs::tuple<int &, const char &>(number, letter)),
           "(5, 'c')");
  CHECK_EQ(say::with("{}", hs::pair<const int &, int>(number, 6)), "(5, 6)");
}

CONSTEXPR_TEST(format, write_a_tuple_without_brackets) {
  CHECK_EQ(say::with("{:n}", two), "7, 'x'");
  CHECK_EQ(say::with("{:n}", three), R"(1, "a\tb", 0.5)");
  CHECK_EQ(say::with("{:m}", two), "7: 'x'");
  CHECK_EQ(say::with("{:m}", hs::tuple<int, int>(1, 2)), "1: 2");
}

CONSTEXPR_20_TEST(format, give_a_tuple_a_width) {
  CHECK_EQ(say::with("{:10}|", two), "(7, 'x')  |");
  CHECK_EQ(say::with("{:>10}|", two), "  (7, 'x')|");
  CHECK_EQ(say::with("{:_^11n}|{:*<{}m}|", two, two, 8),
           "__7, 'x'___|7: 'x'**|");
  CHECK_EQ(say::with("{:>5}|", hs::tuple<>()), "   ()|");
  CHECK_EQ(
      say::with("{::>10}", hs::array<hs::pair<int, int>, 2>{{{1, 2}, {3, 4}}}),
      "[    (1, 2),     (3, 4)]");
}

TEST(format, refuse_what_a_tuple_has_not) {
  const char *const letter =
      "no argument of this type is written as its field says";
  for (const char *const text :
       {"{:d}", "{:s}", "{:?}", "{:?s}", "{:nm}", "{:mn}", "{:nn}", "{::}",
        "{:n:}", "{:m:}", "{:.3}", "{:05}", "{:+}", "{:5x}"}) {
    CHECK_EQ(say::mistake(text, two), letter);
  }
  CHECK_EQ(say::mistake("{:m}", three), letter);
  CHECK_EQ(say::mistake("{:m}", hs::tuple<int>(3)), letter);
  CHECK_EQ(say::mistake("{:n", two), "a { has no }");
}

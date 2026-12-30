// How the one text that Windows gives a program becomes its arguments. Most
// examples are the ones of Microsoft.
#include "check.hpp"

#include <headstart/detail/start_arguments.hpp>

namespace {

struct split {
  constexpr explicit split(const char *line) {
    for (int i = 0; line[i] != '\0'; ++i) {
      text[i] = line[i];
    }
    count = headstart::detail::start::split_arguments(text, arguments);
  }
  [[nodiscard]] constexpr bool has(int number, const char *expected) const {
    const char *found = arguments[number];
    while (*found != '\0' && *found == *expected) {
      ++found;
      ++expected;
    }
    return *found == *expected;
  }
  char text[100] = {};
  char *arguments[8] = {};
  int count = 0;
};

} // namespace

CONSTEXPR_TEST(start, arguments_have_gaps_between_them) {
  const split words("program  one\ttwo \t three ");
  CHECK_EQ(words.count, 4);
  CHECK(words.has(0, "program") && words.has(1, "one"));
  CHECK(words.has(2, "two") && words.has(3, "three"));
  CHECK(words.arguments[4] == nullptr);
}

CONSTEXPR_TEST(start, the_name_of_the_program_keeps_its_backslashes) {
  const split words(R"("C:\a folder\"program.exe "one two")");
  CHECK_EQ(words.count, 2);
  CHECK(words.has(0, R"(C:\a folder\program.exe)"));
  CHECK(words.has(1, "one two"));
  CHECK_EQ(split("").count, 0);
}

CONSTEXPR_TEST(start, an_argument_can_have_gaps_in_quotation_marks) {
  const split words(R"(p "abc" d"e f"g "" h"i)");
  CHECK_EQ(words.count, 5);
  CHECK(words.has(1, "abc") && words.has(2, "de fg") && words.has(3, ""));
  CHECK(words.has(4, "hi"));
}

CONSTEXPR_TEST(start, only_a_backslash_before_a_quotation_mark_is_special) {
  const split words(R"(p a\\b \ a\\\"b a\\\\"b c" \")");
  CHECK_EQ(words.count, 6);
  CHECK(words.has(1, R"(a\\b)") && words.has(2, R"(\)"));
  CHECK(words.has(3, R"(a\"b)") && words.has(4, R"(a\\b c)"));
  CHECK(words.has(5, R"(")"));
}

CONSTEXPR_TEST(start, two_quotation_marks_inside_of_others_are_one) {
  const split words(R"(p a"b"" c d)");
  CHECK_EQ(words.count, 2);
  CHECK(words.has(1, R"(ab" c d)"));
}

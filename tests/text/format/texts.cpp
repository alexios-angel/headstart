#include "check.hpp"
#include "say.hpp"

CONSTEXPR_TEST(format, every_kind_of_text) {
  const char *const pointer = "pointer";
  char own[] = "own";
  char *const changeable = own;
  CHECK_EQ(say::with("{} {} {}", "literal", pointer, hs::string_view("view")),
           "literal pointer view");
  CHECK_EQ(say::with("{} {}", own, changeable), "own own");
}
CONSTEXPR_20_TEST(format, string) {
  const hs::string text = "a string";
  CHECK_EQ(hs::format("{}!", text), "a string!");
  CHECK_EQ(hs::format("{}!", hs::string("another")), "another!");
}

CONSTEXPR_TEST(format, text_with_a_zero_in_it) {
  CHECK_EQ(say::with("{}", hs::string_view("a\0b", 3)),
           hs::string_view("a\0b", 3));
  CHECK_EQ(say::with("{}|", "a\0b"), "a|");
  CHECK_EQ(say::with(hs::string_view("a\0{}", 4), 1),
           hs::string_view("a\0001", 3));
}

CONSTEXPR_TEST(format, text_in_a_field) {
  CHECK_EQ(say::with("{:s}{:5s}|", "ab", "cd"), "abcd   |");
  CHECK_EQ(say::with("{:-^8}", "mid"), "--mid---");
}

CONSTEXPR_TEST(format, precision_cuts_a_text) {
  CHECK_EQ(say::with("{:.3}", "abcdef"), "abc");
  CHECK_EQ(say::with("{:.0}|", "abcdef"), "|");
  CHECK_EQ(say::with("{:.9}", "abcdef"), "abcdef");
  CHECK_EQ(say::with("{:5.3}|{:>5.3s}|", "abcdef", "abcdef"), "abc  |  abc|");
}

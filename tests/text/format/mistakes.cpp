#include "check.hpp"
#include "say.hpp"

// A mistake in a constant is an error, so these only run.
TEST(format, unfinished_field) {
  const char *const words = "a { has no }";
  CHECK_EQ(say::mistake("{", 1), words);
  CHECK_EQ(say::mistake("a{", 1), words);
  CHECK_EQ(say::mistake("{:", 1), words);
  CHECK_EQ(say::mistake("{0", 1), words);
  CHECK_EQ(say::mistake("{:5", 1), words);
  CHECK_EQ(say::mistake("{:d", 1), words);
  CHECK_EQ(say::mistake("{x}", 1), words);
  CHECK_EQ(say::mistake("{ }", 1), words);
  CHECK_EQ(say::mistake("{0x}", 1), words);
  CHECK_EQ(say::mistake("{01}", 1, 2), words);
  CHECK_EQ(say::mistake("{0:{01}}", 1, 2), words);
  CHECK_EQ(say::mistake("{:{", 1, 2), words);
  CHECK_EQ(say::mistake("{:{1}", 1, 2), "some fields say the number of their "
                                        "argument, others don't");
  CHECK_EQ(say::mistake("{0:{1", 1, 2), words);
  CHECK_EQ(say::mistake("{0:{1}", 1, 2), words);
  CHECK_EQ(say::mistake("{:{:}}", 1, 2), words);
  CHECK_EQ(say::mistake("{{{", 1), words);
}

TEST(format, lonely_brace) {
  const char *const words = "a } stands alone: }} writes one";
  CHECK_EQ(say::mistake("}", 1), words);
  CHECK_EQ(say::mistake("}a", 1), words);
  CHECK_EQ(say::mistake("{}}", 1), words);
  CHECK_EQ(say::mistake("{{}", 1), words);
  CHECK_EQ(say::mistake("} }", 1), words);
  // The } ends the field, so it can't fill it.
  CHECK_EQ(say::mistake("{:}>5}", 1), words);
}

TEST(format, missing_argument) {
  const char *const words = "a field asks for an argument that isn't there";
  CHECK_EQ(say::mistake("{}"), words);
  CHECK_EQ(say::mistake("{} {}", 1), words);
  CHECK_EQ(say::mistake("{1}", 1), words);
  CHECK_EQ(say::mistake("{:{}}", 1), words);
  CHECK_EQ(say::mistake("{:.{}}", "a"), words);
  CHECK_EQ(say::mistake("{0:{1}}", 1), words);
  CHECK_EQ(say::mistake("{2147483647}", 1), words);
  CHECK_EQ(say::mistake("{17}", 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14,
                        15, 16, 17),
           words);
}

TEST(format, numbers_for_some_fields_only) {
  const char *const words =
      "some fields say the number of their argument, others don't";
  CHECK_EQ(say::mistake("{0} {}", 1), words);
  CHECK_EQ(say::mistake("{} {0}", 1), words);
  CHECK_EQ(say::mistake("{0:{}}", 1, 2), words);
  CHECK_EQ(say::mistake("{:{1}}", 1, 2), words);
}

TEST(format, number_that_is_too_large) {
  const char *const words = "a number is too large";
  CHECK_EQ(say::mistake("{2147483648}", 1), words);
  CHECK_EQ(say::mistake("{:2147483648}", 1), words);
  CHECK_EQ(say::mistake("{:99999999999999999999}", 1), words);
  CHECK_EQ(say::mistake("{:.2147483648f}", 1.0), words);
  CHECK_EQ(say::mistake("{:{}}", 1, 2147483648U), words);
  CHECK_EQ(say::mistake("{:{}}", 1, 1LL << 40), words);
}

TEST(format, fill_that_is_no_character) {
  const char *const words =
      "neither { nor a part of a character can fill a field";
  CHECK_EQ(say::mistake("{:{<5}", 1), words);
  CHECK_EQ(say::mistake("{:\xff<5}", 1), words);
  CHECK_EQ(say::mistake("{:\xa9<5}", 1), words);
}

TEST(format, letter_for_another_type) {
  const char *const words =
      "no argument of this type is written as its field says";
  CHECK_EQ(say::mistake("{:s}", 1), words);
  CHECK_EQ(say::mistake("{:f}", 1), words);
  CHECK_EQ(say::mistake("{:d}", 1.0), words);
  CHECK_EQ(say::mistake("{:c}", 1.0), words);
  CHECK_EQ(say::mistake("{:s}", 1.0), words);
  CHECK_EQ(say::mistake("{:d}", "a"), words);
  CHECK_EQ(say::mistake("{:c}", "a"), words);
  CHECK_EQ(say::mistake("{:c}", true), words);
  CHECK_EQ(say::mistake("{:f}", true), words);
  CHECK_EQ(say::mistake("{:s}", 'a'), words);
  CHECK_EQ(say::mistake("{:p}", 1), words);
  CHECK_EQ(say::mistake("{:x}", nullptr), words);
  CHECK_EQ(say::mistake("{:D}", 1), words);
  CHECK_EQ(say::mistake("{:O}", 1), words);
  CHECK_EQ(say::mistake("{:y}", 1), words);
  CHECK_EQ(say::mistake("{:dd}", 1), words);
  CHECK_EQ(say::mistake("{:d }", 1), words);
  CHECK_EQ(say::mistake("{:5 }", 1), words);
  CHECK_EQ(say::mistake("{:\x7f}", 1), words);
  CHECK_EQ(say::mistake("{:!}", 1), words);
}

TEST(format, sign_or_zeros_for_no_number) {
  const char *const words = "+, -, #, 0, L and a space are for numbers";
  CHECK_EQ(say::mistake("{:+}", "a"), words);
  CHECK_EQ(say::mistake("{:-}", "a"), words);
  CHECK_EQ(say::mistake("{: }", "a"), words);
  CHECK_EQ(say::mistake("{:#}", "a"), words);
  CHECK_EQ(say::mistake("{:05}", "a"), words);
  CHECK_EQ(say::mistake("{:L}", "a"), words);
  CHECK_EQ(say::mistake("{:+}", 'a'), words);
  CHECK_EQ(say::mistake("{:#c}", 'a'), words);
  CHECK_EQ(say::mistake("{:05}", 'a'), words);
  CHECK_EQ(say::mistake("{:+}", true), words);
  CHECK_EQ(say::mistake("{:#s}", true), words);
  CHECK_EQ(say::mistake("{:05}", true), words);
  CHECK_EQ(say::mistake("{:+}", nullptr), words);
  CHECK_EQ(say::mistake("{:#p}", nullptr), words);
  CHECK_EQ(say::mistake("{:L}", nullptr), words);
}

TEST(format, precision_for_a_whole_number) {
  const char *const words =
      "only a text or a floating-point number has a precision";
  CHECK_EQ(say::mistake("{:.3}", 1), words);
  CHECK_EQ(say::mistake("{:.3d}", 1), words);
  CHECK_EQ(say::mistake("{:.{}}", 1, 2), words);
  CHECK_EQ(say::mistake("{:.3}", true), words);
  CHECK_EQ(say::mistake("{:.3}", 'a'), words);
  CHECK_EQ(say::mistake("{:.3}", nullptr), words);
  CHECK_EQ(say::mistake("{:.3c}", 65), words);
}

TEST(format, precision_without_digits) {
  const char *const words = "a precision has no digits behind its point";
  CHECK_EQ(say::mistake("{:.}", 1.0), words);
  CHECK_EQ(say::mistake("{:.f}", 1.0), words);
  CHECK_EQ(say::mistake("{:5.}", 1.0), words);
  CHECK_EQ(say::mistake("{:.-1}", 1.0), words);
}

TEST(format, width_that_is_no_whole_number) {
  const char *const words =
      "the argument for a width or a precision is no whole number";
  CHECK_EQ(say::mistake("{:{}}", 1, 2.0), words);
  CHECK_EQ(say::mistake("{:{}}", 1, 'a'), words);
  CHECK_EQ(say::mistake("{:{}}", 1, true), words);
  CHECK_EQ(say::mistake("{:{}}", 1, "a"), words);
  CHECK_EQ(say::mistake("{:.{}}", 1.0, 2.0), words);
}

TEST(format, width_that_is_negative) {
  const char *const words =
      "the argument for a width or a precision is negative";
  CHECK_EQ(say::mistake("{:{}}", 1, -1), words);
  CHECK_EQ(say::mistake("{:{}}", 1, -1LL), words);
  CHECK_EQ(say::mistake("{:.{}}", 1.0, -1), words);
}

TEST(format, number_that_is_no_character) {
  const char *const words =
      "a number is written as a character that there isn't";
  CHECK_EQ(say::mistake("{:c}", 256), words);
  CHECK_EQ(say::mistake("{:c}", -129), words);
  CHECK_EQ(say::mistake("{:c}", 1ULL << 40), words);
  CHECK_EQ(say::mistake("{:c}", 127), "nothing");
}

TEST(format, two_widths_or_align_behind_the_sign) {
  const char *const words =
      "no argument of this type is written as its field says";
  CHECK_EQ(say::mistake("{:+<5}", 1), "nothing"); // '+' is the fill
  CHECK_EQ(say::mistake("{:+>}", 1), "nothing");
  CHECK_EQ(say::mistake("{:#<<5}", 1), words);
  CHECK_EQ(say::mistake("{:05<}", 1), words);
  CHECK_EQ(say::mistake("{:-5}", 1), "nothing");
  CHECK_EQ(say::mistake("{:0+5}", 1), words);
}

TEST(format, error_is_a_runtime_error) {
  try {
    static_cast<void>(hs::vformat("{", hs::make_format_args()));
    CHECK(false);
  } catch (const hs::runtime_error &error) {
    CHECK_EQ(hs::string_view(error.what()), "a { has no }");
  }
  const hs::format_error own("own words");
  CHECK_EQ(hs::string_view(own.what()), "own words");
  const hs::format_error other(hs::string("other words"));
  CHECK_EQ(hs::string_view(other.what()), "other words");
}

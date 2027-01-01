#include "check.hpp"
#include "say.hpp"

CONSTEXPR_TEST(format, width) {
  CHECK_EQ(say::with("{:4}|{:4}", 42, "ab"), "  42|ab  ");
  CHECK_EQ(say::with("{:2}|{:1}", 42, "ab"), "42|ab");
  CHECK_EQ(say::with("{:10}", 1), "         1");
}

CONSTEXPR_TEST(format, aligned) {
  CHECK_EQ(say::with("{:<6}|{:>6}|{:^6}", 42, 42, 42), "42    |    42|  42  ");
  CHECK_EQ(say::with("{:<6}|{:>6}|{:^6}", "ab", "ab", "ab"),
           "ab    |    ab|  ab  ");
}

CONSTEXPR_TEST(format, middle_leans_to_the_left) {
  CHECK_EQ(say::with("{:^5}|{:^4}", "ab", "a"), " ab  | a  ");
  CHECK_EQ(say::with("{:*^5}", 42), "*42**");
}

CONSTEXPR_TEST(format, fill) {
  CHECK_EQ(say::with("{:*<5}{:->5}{:.^5}", 1, 2, 3), "1****----2..3..");
  CHECK_EQ(say::with("{:<<5}{:>>5}{:^^5}", 1, 2, 3), "1<<<<>>>>2^^3^^");
  CHECK_EQ(say::with("{:0<5}{: >5}", 1, 2), "10000    2");
}

CONSTEXPR_TEST(format, fill_of_more_than_one_unit) {
  CHECK_EQ(say::with("{:\xc3\xa9>3}", 1), "\xc3\xa9\xc3\xa9"
                                          "1");
  CHECK_EQ(say::with("{:\xf0\x9f\x98\x80^5}", 1),
           "\xf0\x9f\x98\x80\xf0\x9f\x98\x80"
           "1\xf0\x9f\x98\x80\xf0\x9f\x98\x80");
}

CONSTEXPR_TEST(format, align_without_width) {
  CHECK_EQ(say::with("{:<}{:>}{:^}{:*<}", 1, 2, 3, 4), "1234");
}

CONSTEXPR_TEST(format, field_wider_than_a_buffer) {
  const auto all = say::with("{:>300}|", 1);
  CHECK_EQ(all.size, 301u);
  CHECK(all.view().substr(298) == " 1|");
  CHECK(all.view().find_first_not_of(' ') == 299);
}

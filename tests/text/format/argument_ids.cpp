#include "check.hpp"
#include "say.hpp"

CONSTEXPR_TEST(format, fields_in_order) {
  CHECK_EQ(say::with("{} {} {}", 1, 2, 3), "1 2 3");
  CHECK_EQ(say::with("{:} {:}", 1, 2), "1 2");
}

CONSTEXPR_TEST(format, fields_with_numbers) {
  CHECK_EQ(say::with("{0} {1}", 1, 2), "1 2");
  CHECK_EQ(say::with("{1} {0} {1}", 1, 2), "2 1 2");
  CHECK_EQ(say::with("{0:} {0:d}", 1), "1 1");
}

CONSTEXPR_TEST(format, arguments_left_over) {
  CHECK_EQ(say::with("{}", 1, 2, 3), "1");
  CHECK_EQ(say::with("{2}", 1, 2, 3), "3");
  CHECK_EQ(say::with("none", 1), "none");
}

CONSTEXPR_TEST(format, width_from_an_argument) {
  CHECK_EQ(say::with("{:{}}", 1, 4), "   1");
  CHECK_EQ(say::with("{0:{1}} {0}", 1, 4), "   1 1");
  CHECK_EQ(say::with("{:{}}|{}", 1, 4, 5), "   1|5");
  CHECK_EQ(say::with("{:{}}", 1, 0), "1");
  CHECK_EQ(say::with("{:{}}", 1, 4U), "   1");
  CHECK_EQ(say::with("{:{}}", 1, 4LL), "   1");
  CHECK_EQ(say::with("{:{}}", 1, 4ULL), "   1");
  CHECK_EQ(say::with("{:{}}", 1, static_cast<short>(4)), "   1");
}

CONSTEXPR_TEST(format, precision_from_an_argument) {
  CHECK_EQ(say::with("{:.{}f}", 1.5, 3), "1.500");
  CHECK_EQ(say::with("{:{}.{}f}", 1.5, 7, 3), "  1.500");
  CHECK_EQ(say::with("{0:{2}.{1}f}", 1.5, 3, 7), "  1.500");
  CHECK_EQ(say::with("{:.{}}", "abcdef", 3), "abc");
}

CONSTEXPR_TEST(format, more_than_16_arguments) {
  CHECK_EQ(say::with("{}{}{}{}{}{}{}{}{}{}{}{}{}{}{}{}{}", 1, 2, 3, 4, 5, 6, 7,
                     8, 9, 10, 11, 12, 13, 14, 15, 16, 17),
           "1234567891011121314151617");
  CHECK_EQ(say::with("{16}{15}{0}", 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13,
                     14, 15, 'x', "yz"),
           "yzx1");
}
CONSTEXPR_TEST(format, exactly_16_arguments) {
  CHECK_EQ(say::with("{}{}{}{}{}{}{}{}{}{}{}{}{}{}{}{}", 1, 2, 3, 4, 5, 6, 7, 8,
                     9, 10, 11, 12, 13, 14, 15, "end"),
           "123456789101112131415end");
}

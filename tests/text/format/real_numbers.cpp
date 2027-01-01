#include "check.hpp"
#include "say.hpp"

#include <headstart/limits.hpp>

CONSTEXPR_TEST(format, shortest_text_of_a_real_number) {
  CHECK_EQ(say::with("{} {} {}", 0.0, -0.0, 1.0), "0 -0 1");
  CHECK_EQ(say::with("{} {} {}", 0.1, 3.14, 1e100), "0.1 3.14 1e+100");
  CHECK_EQ(say::with("{} {}", 0.1F, 16777216.0F), "0.1 16777216");
  CHECK_EQ(say::with("{} {}", 1e-5, 123456789012.5), "1e-05 123456789012.5");
  // Zeros for what the fewest digits leave out would make another number.
  CHECK_EQ(say::with("{} {}", 123456789012.0F, 123456789012.0),
           "123456790528 123456789012");
  CHECK_EQ(say::with("{}", -2.2250738585072014e-308),
           "-2.2250738585072014e-308");
}

CONSTEXPR_TEST(format, every_letter_for_real_numbers) {
  CHECK_EQ(say::with("{:f} {:F}", 1.5, 1.5), "1.500000 1.500000");
  CHECK_EQ(say::with("{:e} {:E}", 1234.5, 1234.5), "1.234500e+03 1.234500E+03");
  CHECK_EQ(say::with("{:g} {:G}", 1e-10, 1e-10), "1e-10 1E-10");
  CHECK_EQ(say::with("{:g} {:g}", 100000.0, 1000000.0), "100000 1e+06");
  CHECK_EQ(say::with("{:a} {:A}", 0.15625, 171.0), "1.4p-3 1.56P+7");
}

CONSTEXPR_TEST(format, precision_of_a_real_number) {
  CHECK_EQ(say::with("{:.2f} {:.0f} {:.1f}", 3.14159, 2.5, 0.25), "3.14 2 0.2");
  CHECK_EQ(say::with("{:.2e} {:.0e}", 3.14159, 2.5), "3.14e+00 2e+00");
  CHECK_EQ(say::with("{:.3g} {:.0g}", 3.14159, 2.5), "3.14 2");
  CHECK_EQ(say::with("{:.3} {:.10}", 3.14159, 2.5), "3.14 2.5");
  CHECK_EQ(say::with("{:.2a} {:.0a}", 3.14159, 1.0), "1.92p+1 1p+0");
  // The smallest floats have zeros in front, as from to_chars().
  CHECK_EQ(say::with("{:.3a} {:.3a}", 3e-39F, 3e-39), "0.415p-126 1.055p-128");
  CHECK_EQ(say::with("{:.1a} {:a}", 1e-45F, 1e-45F), "0.0p-126 1p-149");
}

CONSTEXPR_TEST(format, sign_of_a_real_number) {
  CHECK_EQ(say::with("{:+} {: } {:-}", 1.5, 1.5, 1.5), "+1.5  1.5 1.5");
  CHECK_EQ(say::with("{:+} {: } {:-}", -1.5, -1.5, -1.5), "-1.5 -1.5 -1.5");
  CHECK_EQ(say::with("{:+f} {:+f}", 0.0, -0.0), "+0.000000 -0.000000");
}

CONSTEXPR_TEST(format, real_number_in_a_field) {
  CHECK_EQ(say::with("{:8}|{:<8}|{:^8}|", 1.5, 1.5, 1.5),
           "     1.5|1.5     |  1.5   |");
  CHECK_EQ(say::with("{:08}|{:08}|{:+08.2f}", 1.5, -1.5, 1.5),
           "000001.5|-00001.5|+0001.50");
  CHECK_EQ(say::with("{:012e}", 1.5), "1.500000e+00");
  CHECK_EQ(say::with("{:*<08}", 1.5), "1.5*****");
}

CONSTEXPR_TEST(format, infinity_and_nan) {
  constexpr double infinity = hs::numeric_limits<double>::infinity();
  constexpr double nan = hs::numeric_limits<double>::quiet_NaN();
  CHECK_EQ(say::with("{} {} {}", infinity, -infinity, nan), "inf -inf nan");
  CHECK_EQ(say::with("{:F} {:E} {:G} {:A}", infinity, -infinity, nan, nan),
           "INF -INF NAN NAN");
  CHECK_EQ(say::with("{:+} {: } {:+}", infinity, infinity, nan),
           "+inf  inf +nan");
  CHECK_EQ(say::with("{:.1f} {:#} {:#g}", infinity, infinity, nan),
           "inf inf nan");
  // Zeros in front of them would make no number.
  CHECK_EQ(say::with("{:06}|{:06}|{:<06}|", infinity, -infinity, nan),
           "   inf|  -inf|nan   |");
}

CONSTEXPR_TEST(format, point_that_is_always_there) {
  CHECK_EQ(say::with("{:#} {:#}", 1.0, 1.5), "1. 1.5");
  CHECK_EQ(say::with("{:#} {:#.0e}", 1e100, 1.0), "1.e+100 1.e+00");
  CHECK_EQ(say::with("{:#.0f} {:#.0a} {:#a}", 1.0, 1.0, 1.0), "1. 1.p+0 1.p+0");
  CHECK_EQ(say::with("{:#.3}", 1.0), "1.");
}

CONSTEXPR_TEST(format, zeros_that_g_keeps) {
  CHECK_EQ(say::with("{:#g} {:#g} {:#g}", 1.0, 0.0, 0.0001),
           "1.00000 0.00000 0.000100000");
  CHECK_EQ(say::with("{:#g} {:#G}", 100000.0, 1e6), "100000. 1.00000E+06");
  CHECK_EQ(say::with("{:#.3g} {:#.0g} {:#.1g}", 12.0, 1.0, 20.0),
           "12.0 1. 2.e+01");
  CHECK_EQ(say::with("{:#12g}|{:#012g}", 1.5, -1.5),
           "     1.50000|-00001.50000");
}

CONSTEXPR_TEST(format, many_digits) {
  CHECK_EQ(say::with("{:.30f}", 0.1), "0.100000000000000005551115123126");
  CHECK_EQ(say::with("{:.0f}", 1e30), "1000000000000000019884624838656");
  CHECK_EQ(say::with("{:.70f}", 0.5),
           "0.5000000000000000000000000000000000000000000000000000000000000000"
           "000000");
  CHECK_EQ(say::with("{:f}", 1e80),
           "1000000000000000000266098647083672765374024011812008090981319774"
           "53489758916313088.000000");
}

// An array that could hold these has no place in a constant.
TEST(format, more_digits_than_a_number_has) {
  const hs::string half = hs::format("{:.3000f}", 0.5);
  CHECK_EQ(half.size(), 3002u);
  CHECK_EQ(half.find_first_not_of('0', 3), hs::string::npos);
  CHECK_EQ(half.substr(0, 4), "0.50");
  const hs::string power = hs::format("{:.2000e}", 2.0);
  CHECK_EQ(power.size(), 2006u);
  CHECK_EQ(power.substr(2000), "00e+00");
  CHECK_EQ(power.find_first_not_of('0', 2), 2002u);
  CHECK_EQ(hs::format("{:.2000}", 0.1), hs::format("{:.60}", 0.1));
  CHECK_EQ(hs::format("{:#.2000g}", 0.5).size(), 2002u);
  CHECK_EQ(hs::format("{:.2000a}", 1.0).size(), 2005u);
}

// The smallest number has the most digits behind its point.
TEST(format, smallest_and_largest_number) {
  const double smallest = hs::numeric_limits<double>::denorm_min();
  const hs::string all = hs::format("{:.1074f}", smallest);
  CHECK_EQ(all.size(), 1076u);
  CHECK_EQ(all.substr(1070), "265625");
  CHECK_EQ(hs::format("{:.1080f}", smallest), all + "000000");
  const hs::string largest =
      hs::format("{:.1074f}", -(hs::numeric_limits<double>::max)());
  CHECK_EQ(largest.size(), 1u + 309 + 1 + 1074);
  CHECK_EQ(hs::format("{:#.1074f}", -(hs::numeric_limits<double>::max)()),
           largest);
}

#include "same_number.hpp"

#include <headstart/cmath.hpp>

CONSTEXPR_TEST(cmath, frexp) {
  int exponent = 99;
  CHECK_SAME(hs::frexp(-3.0, &exponent), -0.75);
  CHECK_EQ(exponent, 2);
  CHECK_SAME(hs::frexp(5e-324, &exponent), 0.5);
  CHECK_EQ(exponent, -1073);
  CHECK_SAME(hs::frexp(0.5, &exponent), 0.5);
  CHECK_EQ(exponent, 0);
  CHECK_SAME(hs::frexp(-0.0, &exponent), -0.0);
  CHECK_EQ(exponent, 0);
  CHECK_SAME(hs::frexp(-inf, &exponent), -inf);
  CHECK_SAME(hs::frexp(not_a_number, &exponent), not_a_number);
  CHECK_SAME(hs::frexpf(8.0F, &exponent), 0.5F);
  CHECK_EQ(exponent, 4);
  CHECK_SAME(hs::frexpl(10.0L, &exponent), 0.625L);
  CHECK_EQ(exponent, 4);
}
CONSTEXPR_TEST(cmath, ldexp) {
  CHECK_SAME(hs::ldexp(0.75, 2), 3.0);
  CHECK_SAME(hs::ldexp(-1.0, -1074), -5e-324);
  CHECK_SAME(hs::ldexp(1.0, -1075), 0.0);
  CHECK_SAME(hs::ldexp(1.5, -1075), 5e-324);
  CHECK_SAME(hs::ldexp(5e-324, 2097), 0x1p+1023);
  CHECK_SAME(hs::ldexp(-1.0, 1024), -inf);
  CHECK_SAME(hs::ldexp(1.0, 2147483647), inf);
  CHECK_SAME(hs::ldexp(-1.0, -2147483647 - 1), -0.0);
  CHECK_SAME(hs::ldexp(-0.0, 5), -0.0);
  CHECK_SAME(hs::ldexp(inf, -5), inf);
  CHECK_SAME(hs::ldexp(not_a_number, 5), not_a_number);
  CHECK_SAME(hs::ldexpf(1.0F, -149), 0x1p-149F);
  CHECK_SAME(hs::ldexpl(1.0L, 3), 8.0L);
}
CONSTEXPR_TEST(cmath, scalbn) {
  CHECK_SAME(hs::scalbn(3.0, 4), 48.0);
  CHECK_SAME(hs::scalbnf(3.0F, -1), 1.5F);
  CHECK_SAME(hs::scalbnl(3.0L, 1), 6.0L);
  CHECK_SAME(hs::scalbln(3.0, -2147483647L), 0.0);
  CHECK_SAME(hs::scalblnf(3.0F, 2147483647L), hs::fabsf(__builtin_huge_valf()));
  CHECK_SAME(hs::scalblnl(3.0L, 2L), 12.0L);
}
CONSTEXPR_TEST(cmath, logb) {
  CHECK_SAME(hs::logb(10.0), 3.0);
  CHECK_SAME(hs::logb(-0.4), -2.0);
  CHECK_SAME(hs::logb(5e-324), -1074.0);
  CHECK_SAME(hs::logb(0.0), -inf);
  CHECK_SAME(hs::logb(-inf), inf);
  CHECK_SAME(hs::logb(not_a_number), not_a_number);
  CHECK_SAME(hs::logbf(8.0F), 3.0F);
  CHECK_SAME(hs::logbl(8.0L), 3.0L);
}
CONSTEXPR_TEST(cmath, ilogb) {
  CHECK_EQ(hs::ilogb(10.0), 3);
  CHECK_EQ(hs::ilogb(-0.4), -2);
  CHECK_EQ(hs::ilogb(5e-324), -1074);
  CHECK_EQ(hs::ilogb(-inf), 2147483647);
  CHECK_EQ(hs::ilogbf(8.0F), 3);
  CHECK_EQ(hs::ilogbl(8.0L), 3);
}
CONSTEXPR_TEST(cmath, modf) {
  double whole = 99;
  CHECK_SAME(hs::modf(-3.25, &whole), -0.25);
  CHECK_SAME(whole, -3.0);
  CHECK_SAME(hs::modf(-0.25, &whole), -0.25);
  CHECK_SAME(whole, -0.0);
  CHECK_SAME(hs::modf(-7.0, &whole), -0.0);
  CHECK_SAME(whole, -7.0);
  CHECK_SAME(hs::modf(-inf, &whole), -0.0);
  CHECK_SAME(whole, -inf);
  CHECK_SAME(hs::modf(not_a_number, &whole), not_a_number);
  CHECK_SAME(whole, not_a_number);
}
CONSTEXPR_TEST(cmath, modf_types) {
  float whole = 99;
  CHECK_SAME(hs::modf(2.5F, &whole), 0.5F);
  CHECK_SAME(whole, 2.0F);
  CHECK_SAME(hs::modff(-2.5F, &whole), -0.5F);
  CHECK_SAME(whole, -2.0F);
  long double long_whole = 99;
  CHECK_SAME(hs::modfl(2.5L, &long_whole), 0.5L);
  CHECK_SAME(long_whole, 2.0L);
}

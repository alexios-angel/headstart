#include "same_number.hpp"

#include <headstart/cmath.hpp>

// The values are those of GNU MPFR, which returns the nearest number.
CONSTEXPR_TEST(cmath, pow) {
  CHECK_EQ(hs::pow(2.0, 0.5), 0x1.6a09e667f3bcdp+0);
  CHECK_EQ(hs::pow(1.0000001, 1e8), 0x1.5829d1d3f9926p+14);
  CHECK_EQ(hs::pow(-3.0, 3.0), -0x1.bp+4);
  CHECK_EQ(hs::pow(94906267.0, 2.0), 0x1.0000007c84becp+53);
  CHECK_EQ(hs::pow(0.1, -300.0), 0x1.7e43c8800752cp+996);
  CHECK_EQ(hs::powf(4097.0F, 2.0F), 0x1.002p+24F);
  CHECK_EQ(hs::powl(10.0L, 0.125L), 0x1.5561a91ba81443ddc7327cc4b3307dp+0L);
}
CONSTEXPR_TEST(cmath, sqrt) {
  CHECK_EQ(hs::sqrt(2.0), 0x1.6a09e667f3bcdp+0);
  CHECK_EQ(hs::sqrt(0.1), 0x1.43d136248490fp-2);
  CHECK_EQ(hs::sqrt(1e-310), 0x1.1297872d9cbaep-515);
  CHECK_EQ(hs::sqrt(1.7976931348623157e308), 0x1.fffffffffffffp+511);
  CHECK_EQ(hs::sqrt(152415787532388367501905199875019052100.0),
           0x1.56a95319d63e1p+63);
  CHECK_EQ(hs::sqrtf(2.0F), 0x1.6a09e6p+0F);
  CHECK_EQ(hs::sqrtl(2.0L), 0x1.6a09e667f3bcc908b2fb1366ea957dp+0L);
}
CONSTEXPR_TEST(cmath, sqrt_special) {
  CHECK_SAME(hs::sqrt(0.0), 0.0);
  CHECK_SAME(hs::sqrt(-0.0), -0.0);
  CHECK_SAME(hs::sqrt(4.0), 2.0);
  CHECK_SAME(hs::sqrt(inf), inf);
  CHECK_SAME(hs::sqrt(-1.0), not_a_number);
  CHECK_SAME(hs::sqrt(-inf), not_a_number);
  CHECK_SAME(hs::sqrt(not_a_number), not_a_number);
}
CONSTEXPR_TEST(cmath, cbrt) {
  CHECK_EQ(hs::cbrt(2.0), 0x1.428a2f98d728bp+0);
  CHECK_EQ(hs::cbrt(-27.0), -0x1.8p+1);
  CHECK_EQ(hs::cbrt(1e-300), 0x1.bff2ee48e053p-333);
  CHECK_EQ(hs::cbrt(5e-324), 0x1p-358);
  CHECK_EQ(hs::cbrt(0.1), 0x1.db4c7760bcff3p-2);
  CHECK_EQ(hs::cbrtf(2.0F), 0x1.428a3p+0F);
  CHECK_EQ(hs::cbrtl(2.0L), 0x1.428a2f98d728ae223ddab715be250dp+0L);
}
CONSTEXPR_TEST(cmath, cbrt_special) {
  CHECK_SAME(hs::cbrt(0.0), 0.0);
  CHECK_SAME(hs::cbrt(-0.0), -0.0);
  CHECK_SAME(hs::cbrt(inf), inf);
  CHECK_SAME(hs::cbrt(-inf), -inf);
  CHECK_SAME(hs::cbrt(not_a_number), not_a_number);
}
CONSTEXPR_TEST(cmath, hypot) {
  CHECK_EQ(hs::hypot(1.0, 1.0), 0x1.6a09e667f3bcdp+0);
  CHECK_EQ(hs::hypot(3e200, 4e200), 0x1.a20df0dcd3afp+666);
  CHECK_EQ(hs::hypot(5404319552844597.0, 7205759403792796.0),
           0x1.0000000000002p+53);
  CHECK_EQ(hs::hypot(1e-320, 1e-320), 0x1.65cp-1063);
  CHECK_EQ(hs::hypotf(1.0F, 2.0F), 0x1.1e377ap+1F);
  CHECK_EQ(hs::hypotl(1.0L, 2.0L), 0x1.1e3779b97f4a7c15f39cc0605cedc8p+1L);
}
CONSTEXPR_TEST(cmath, hypot_special) {
  CHECK_SAME(hs::hypot(0.0, -0.0), 0.0);
  CHECK_SAME(hs::hypot(-3.0, 0.0), 3.0);
  CHECK_SAME(hs::hypot(inf, not_a_number), inf);
  CHECK_SAME(hs::hypot(not_a_number, -inf), inf);
  CHECK_SAME(hs::hypot(1.0, not_a_number), not_a_number);
  CHECK_SAME(hs::hypot(1e308, 1.7e308), inf);
  CHECK_SAME(hs::hypot(2.0, -3.0, 6.0), 7.0);
  CHECK_SAME(hs::hypot(1.0, 2, 2.0F), 3.0);
  CHECK_SAME(hs::hypot(not_a_number, 1.0, -inf), inf);
  CHECK_SAME(hs::hypot(1.0, 1.0, not_a_number), not_a_number);
}

CONSTEXPR_TEST(cmath, pow_of_zero) {
  CHECK_SAME(hs::pow(0.0, -3.0), inf);
  CHECK_SAME(hs::pow(-0.0, -3.0), -inf);
  CHECK_SAME(hs::pow(-0.0, -2.0), inf);
  CHECK_SAME(hs::pow(-0.0, -2.5), inf);
  CHECK_SAME(hs::pow(-0.0, -inf), inf);
  CHECK_SAME(hs::pow(0.0, 3.0), 0.0);
  CHECK_SAME(hs::pow(-0.0, 3.0), -0.0);
  CHECK_SAME(hs::pow(-0.0, 2.0), 0.0);
  CHECK_SAME(hs::pow(-0.0, inf), 0.0);
}
CONSTEXPR_TEST(cmath, pow_with_infinity) {
  CHECK_SAME(hs::pow(-1.0, inf), 1.0);
  CHECK_SAME(hs::pow(-1.0, -inf), 1.0);
  CHECK_SAME(hs::pow(0.5, -inf), inf);
  CHECK_SAME(hs::pow(-2.0, -inf), 0.0);
  CHECK_SAME(hs::pow(-0.5, inf), 0.0);
  CHECK_SAME(hs::pow(2.0, inf), inf);
  CHECK_SAME(hs::pow(-inf, -3.0), -0.0);
  CHECK_SAME(hs::pow(-inf, -2.0), 0.0);
  CHECK_SAME(hs::pow(-inf, 3.0), -inf);
  CHECK_SAME(hs::pow(-inf, 2.0), inf);
  CHECK_SAME(hs::pow(-inf, 2.5), inf);
  CHECK_SAME(hs::pow(inf, -0.5), 0.0);
  CHECK_SAME(hs::pow(inf, 0.5), inf);
}
CONSTEXPR_TEST(cmath, pow_with_nan) {
  CHECK_SAME(hs::pow(1.0, not_a_number), 1.0);
  CHECK_SAME(hs::pow(not_a_number, 0.0), 1.0);
  CHECK_SAME(hs::pow(not_a_number, -0.0), 1.0);
  CHECK_SAME(hs::pow(not_a_number, 1.0), not_a_number);
  CHECK_SAME(hs::pow(2.0, not_a_number), not_a_number);
  CHECK_SAME(hs::pow(-2.0, 0.5), not_a_number);
}
CONSTEXPR_TEST(cmath, pow_out_of_range) {
  CHECK_SAME(hs::pow(10.0, 309.0), inf);
  CHECK_SAME(hs::pow(-10.0, 309.0), -inf);
  CHECK_SAME(hs::pow(10.0, -400.0), 0.0);
  CHECK_SAME(hs::pow(-10.0, -401.0), -0.0);
  CHECK_SAME(hs::pow(1e300, 1e300), inf);
  CHECK_SAME(hs::pow(1e300, -1e300), 0.0);
}
// Exactly in the middle between two numbers the even one is right. For squares
// it is always the smaller one, for these cubes the larger one.
CONSTEXPR_TEST(cmath, pow_in_the_middle) {
  CHECK_EQ(hs::pow(134217727.0, 2.0), 0x1.ffffff8000000p+53);
  CHECK_EQ(hs::pow(134217701.0, 2.0), 0x1.fffff2800016cp+53);
  CHECK_EQ(hs::pow(120000001.0, 2.0), 0x1.9945ca9890e00p+53);
  CHECK_EQ(hs::pow(99999999.0, 2.0), 0x1.1c37931ea9f00p+53);
  CHECK_EQ(hs::pow(208067.0, 3.0), 0x1.0002feaf4642ep+53);
  CHECK_EQ(hs::pow(208071.0, 3.0), 0x1.0006c65a241ccp+53);
  CHECK_EQ(hs::pow(225003.0, 3.0), 0x1.43c10514fc06ap+53);
  CHECK_EQ(hs::pow(250007.0, 3.0), 0x1.bc20633f37c84p+53);
}
CONSTEXPR_TEST(cmath, hypot_in_the_middle) {
  CHECK_EQ(hs::hypot(5404319552844597.0, 7205759403792796.0),
           0x1.0000000000002p+53);
  CHECK_EQ(hs::hypot(5404319552844603.0, 7205759403792804.0),
           0x1.0000000000006p+53);
}

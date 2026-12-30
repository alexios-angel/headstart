#include "same_number.hpp"

#include <headstart/cmath.hpp>

// The values are those of GNU MPFR, which returns the nearest number.
CONSTEXPR_TEST(cmath, exp) {
  CHECK_EQ(hs::exp(1.0), 0x1.5bf0a8b145769p+1);
  CHECK_EQ(hs::exp(-0.5), 0x1.368b2fc6f960ap-1);
  CHECK_EQ(hs::exp(700.25), 0x1.2fd8e4cbfa413p+1010);
  CHECK_EQ(hs::exp(-745.0), 0x1p-1074);
  CHECK_EQ(hs::exp(0x1p-60), 0x1p+0);
  CHECK_EQ(hs::expf(1.5F), 0x1.1ed3fep+2F);
  CHECK_EQ(hs::expl(1.5L), 0x1.1ed3fe64fc54157db9196350fa7791p+2L);
}
CONSTEXPR_TEST(cmath, exp_special) {
  CHECK_SAME(hs::exp(0.0), 1.0);
  CHECK_SAME(hs::exp(-0.0), 1.0);
  CHECK_SAME(hs::exp(inf), inf);
  CHECK_SAME(hs::exp(-inf), 0.0);
  CHECK_SAME(hs::exp(not_a_number), not_a_number);
  CHECK_SAME(hs::exp(709.79), inf);
  CHECK_SAME(hs::exp(-746.0), 0.0);
  CHECK_SAME(hs::exp(1e300), inf);
  CHECK_SAME(hs::exp(-1e300), 0.0);
}
CONSTEXPR_TEST(cmath, exp2) {
  CHECK_EQ(hs::exp2(0.5), 0x1.6a09e667f3bcdp+0);
  CHECK_EQ(hs::exp2(-1074.0), 0x1p-1074);
  CHECK_EQ(hs::exp2(-0.75), 0x1.306fe0a31b715p-1);
  CHECK_EQ(hs::exp2(10.0), 0x1p+10);
  CHECK_EQ(hs::exp2(1023.5), 0x1.6a09e667f3bcdp+1023);
  CHECK_EQ(hs::exp2f(0.1F), 0x1.125fbep+0F);
  CHECK_EQ(hs::exp2l(0.75L), 0x1.ae89f995ad3ad5e8734d1773205a8p+0L);
}
CONSTEXPR_TEST(cmath, exp2_special) {
  CHECK_SAME(hs::exp2(-0.0), 1.0);
  CHECK_SAME(hs::exp2(inf), inf);
  CHECK_SAME(hs::exp2(-inf), 0.0);
  CHECK_SAME(hs::exp2(not_a_number), not_a_number);
  CHECK_SAME(hs::exp2(1024.0), inf);
  CHECK_SAME(hs::exp2(-1075.0), 0.0);
  CHECK_SAME(hs::exp2(1e300), inf);
  CHECK_SAME(hs::exp2(-1e300), 0.0);
}
CONSTEXPR_TEST(cmath, expm1) {
  CHECK_EQ(hs::expm1(1.0), 0x1.b7e151628aed3p+0);
  CHECK_EQ(hs::expm1(1e-20), 0x1.79ca10c924223p-67);
  CHECK_EQ(hs::expm1(-0.25), -0x1.c5041854df7d4p-3);
  CHECK_EQ(hs::expm1(-50.0), -0x1p+0);
  CHECK_EQ(hs::expm1(700.0), 0x1.d945df4f8ec8ep+1009);
  CHECK_EQ(hs::expm1f(0.1F), 0x1.aec7b4p-4F);
  CHECK_EQ(hs::expm1l(0.125L), 0x1.10b022db7ae67ce76b441c27035c6ap-3L);
}
CONSTEXPR_TEST(cmath, expm1_special) {
  CHECK_SAME(hs::expm1(0.0), 0.0);
  CHECK_SAME(hs::expm1(-0.0), -0.0);
  CHECK_SAME(hs::expm1(inf), inf);
  CHECK_SAME(hs::expm1(-inf), -1.0);
  CHECK_SAME(hs::expm1(not_a_number), not_a_number);
  CHECK_SAME(hs::expm1(1e300), inf);
  CHECK_SAME(hs::expm1(-1e300), -1.0);
}

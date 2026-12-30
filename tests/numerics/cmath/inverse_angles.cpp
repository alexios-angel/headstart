#include "same_number.hpp"

#include <headstart/cmath.hpp>

// The values are those of GNU MPFR, which returns the nearest number.
CONSTEXPR_TEST(cmath, asin) {
  CHECK_EQ(hs::asin(0.5), 0x1.0c152382d7366p-1);
  CHECK_EQ(hs::asin(-1.0), -0x1.921fb54442d18p+0);
  CHECK_EQ(hs::asin(0.9999999), 0x1.920266447a7fap+0);
  CHECK_EQ(hs::asin(1e-300), 0x1.56e1fc2f8f359p-997);
  CHECK_EQ(hs::asinf(0.1F), 0x1.9a4928p-4F);
  CHECK_EQ(hs::asinl(0.125L), 0x1.00abe0c129e1e0be7587724ea14e04p-3L);
}
CONSTEXPR_TEST(cmath, asin_special) {
  CHECK_SAME(hs::asin(0.0), 0.0);
  CHECK_SAME(hs::asin(-0.0), -0.0);
  CHECK_SAME(hs::asin(1.0000000000000002), not_a_number);
  CHECK_SAME(hs::asin(-inf), not_a_number);
  CHECK_SAME(hs::asin(not_a_number), not_a_number);
}
CONSTEXPR_TEST(cmath, acos) {
  CHECK_EQ(hs::acos(0.5), 0x1.0c152382d7366p+0);
  CHECK_EQ(hs::acos(-1.0), 0x1.921fb54442d18p+1);
  CHECK_EQ(hs::acos(0.9999999), 0x1.d4effc851e7f2p-12);
  CHECK_EQ(hs::acos(1e-300), 0x1.921fb54442d18p+0);
  CHECK_EQ(hs::acos(-0.1), 0x1.abc447ba464a1p+0);
  CHECK_EQ(hs::acosf(0.1F), 0x1.787b22p+0F);
  CHECK_EQ(hs::acosl(0.125L), 0x1.720a392c1d954851badbd6cd2d8e79p+0L);
}
CONSTEXPR_TEST(cmath, acos_special) {
  CHECK_SAME(hs::acos(1.0), 0.0);
  CHECK_SAME(hs::acos(0.0), 0x1.921fb54442d18p+0);
  CHECK_SAME(hs::acos(-1.0000000000000002), not_a_number);
  CHECK_SAME(hs::acos(inf), not_a_number);
  CHECK_SAME(hs::acos(not_a_number), not_a_number);
}
CONSTEXPR_TEST(cmath, atan) {
  CHECK_EQ(hs::atan(1.0), 0x1.921fb54442d18p-1);
  CHECK_EQ(hs::atan(-0.5), -0x1.dac670561bb4fp-2);
  CHECK_EQ(hs::atan(1e300), 0x1.921fb54442d18p+0);
  CHECK_EQ(hs::atan(1e-300), 0x1.56e1fc2f8f359p-997);
  CHECK_EQ(hs::atan(3.0), 0x1.3fc176b7a856p+0);
  CHECK_EQ(hs::atanf(0.1F), 0x1.983e28p-4F);
  CHECK_EQ(hs::atanl(0.125L), 0x1.fd5ba9aac2f6dc65912f313e7d111ep-4L);
}
CONSTEXPR_TEST(cmath, atan_special) {
  CHECK_SAME(hs::atan(0.0), 0.0);
  CHECK_SAME(hs::atan(-0.0), -0.0);
  CHECK_SAME(hs::atan(inf), half_pi);
  CHECK_SAME(hs::atan(-inf), -half_pi);
  CHECK_SAME(hs::atan(not_a_number), not_a_number);
}
CONSTEXPR_TEST(cmath, atan2) {
  CHECK_EQ(hs::atan2(1.0, -1.0), 0x1.2d97c7f3321d2p+1);
  CHECK_EQ(hs::atan2(-0.0, -3.0), -0x1.921fb54442d18p+1);
  CHECK_EQ(hs::atan2(1e-300, 1e300), 0.0);
  CHECK_EQ(hs::atan2(-2.0, 0.5), -0x1.5368c951e9cfdp+0);
  CHECK_EQ(hs::atan2(1.5e-323, 2.0), 0x1p-1074);
  CHECK_EQ(hs::atan2f(0.1F, 3.0F), 0x1.10f732p-5F);
  CHECK_EQ(hs::atan2l(0.125L, 3.0L), 0x1.5522d16b2f5a7639b1dee7f49096eep-5L);
}

CONSTEXPR_TEST(cmath, atan2_of_zero) {
  CHECK_SAME(hs::atan2(0.0, -0.0), 2 * half_pi);
  CHECK_SAME(hs::atan2(-0.0, -0.0), -2 * half_pi);
  CHECK_SAME(hs::atan2(0.0, 0.0), 0.0);
  CHECK_SAME(hs::atan2(-0.0, 0.0), -0.0);
  CHECK_SAME(hs::atan2(0.0, 5.0), 0.0);
  CHECK_SAME(hs::atan2(-0.0, 5.0), -0.0);
  CHECK_SAME(hs::atan2(1.0, -0.0), half_pi);
  CHECK_SAME(hs::atan2(-1.0, 0.0), -half_pi);
}
CONSTEXPR_TEST(cmath, atan2_of_infinity) {
  CHECK_SAME(hs::atan2(1.0, -inf), 2 * half_pi);
  CHECK_SAME(hs::atan2(-1.0, inf), -0.0);
  CHECK_SAME(hs::atan2(inf, -5.0), half_pi);
  CHECK_SAME(hs::atan2(-inf, 5.0), -half_pi);
  CHECK_SAME(hs::atan2(inf, inf), half_pi / 2);
  CHECK_SAME(hs::atan2(-inf, -inf), -0x1.2d97c7f3321d2p+1);
  CHECK_SAME(hs::atan2(not_a_number, 1.0), not_a_number);
  CHECK_SAME(hs::atan2(1.0, not_a_number), not_a_number);
}

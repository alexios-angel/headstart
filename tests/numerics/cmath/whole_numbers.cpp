#include "same_number.hpp"

#include <headstart/cmath.hpp>

CONSTEXPR_TEST(cmath, floor) {
  CHECK_SAME(hs::floor(2.5), 2.0);
  CHECK_SAME(hs::floor(-2.5), -3.0);
  CHECK_SAME(hs::floor(3.0), 3.0);
  CHECK_SAME(hs::floor(-0.0), -0.0);
  CHECK_SAME(hs::floor(-5e-324), -1.0);
  CHECK_SAME(hs::floor(0.9999999999999999), 0.0);
  CHECK_SAME(hs::floor(4503599627370495.5), 4503599627370495.0);
  CHECK_SAME(hs::floor(-4503599627370495.5), -4503599627370496.0);
  CHECK_SAME(hs::floor(-1e300), -1e300);
  CHECK_SAME(hs::floor(-inf), -inf);
  CHECK_SAME(hs::floor(not_a_number), not_a_number);
  CHECK_SAME(hs::floorf(-0.5F), -1.0F);
  CHECK_SAME(hs::floorl(-0.5L), -1.0L);
}
CONSTEXPR_TEST(cmath, ceil) {
  CHECK_SAME(hs::ceil(2.5), 3.0);
  CHECK_SAME(hs::ceil(-2.5), -2.0);
  CHECK_SAME(hs::ceil(-0.5), -0.0);
  CHECK_SAME(hs::ceil(0.0), 0.0);
  CHECK_SAME(hs::ceil(5e-324), 1.0);
  CHECK_SAME(hs::ceil(4503599627370495.5), 4503599627370496.0);
  CHECK_SAME(hs::ceil(1e300), 1e300);
  CHECK_SAME(hs::ceil(inf), inf);
  CHECK_SAME(hs::ceil(not_a_number), not_a_number);
  CHECK_SAME(hs::ceilf(0.5F), 1.0F);
  CHECK_SAME(hs::ceill(0.5L), 1.0L);
}
CONSTEXPR_TEST(cmath, trunc) {
  CHECK_SAME(hs::trunc(2.9), 2.0);
  CHECK_SAME(hs::trunc(-2.9), -2.0);
  CHECK_SAME(hs::trunc(-0.9), -0.0);
  CHECK_SAME(hs::trunc(-0.0), -0.0);
  CHECK_SAME(hs::trunc(-4503599627370495.5), -4503599627370495.0);
  CHECK_SAME(hs::trunc(-1e300), -1e300);
  CHECK_SAME(hs::trunc(-inf), -inf);
  CHECK_SAME(hs::trunc(not_a_number), not_a_number);
  CHECK_SAME(hs::truncf(-1.5F), -1.0F);
  CHECK_SAME(hs::truncl(-1.5L), -1.0L);
}
// Halves go away from 0.
CONSTEXPR_TEST(cmath, round) {
  CHECK_SAME(hs::round(2.5), 3.0);
  CHECK_SAME(hs::round(-2.5), -3.0);
  CHECK_SAME(hs::round(0.49999999999999994), 0.0);
  CHECK_SAME(hs::round(-0.25), -0.0);
  CHECK_SAME(hs::round(4503599627370495.5), 4503599627370496.0);
  CHECK_SAME(hs::round(4503599627370497.0), 4503599627370497.0);
  CHECK_SAME(hs::round(-inf), -inf);
  CHECK_SAME(hs::round(not_a_number), not_a_number);
  CHECK_SAME(hs::roundf(0.49999997F), 0.0F);
  CHECK_SAME(hs::roundl(-0.5L), -1.0L);
}
// Halves go to the even one.
CONSTEXPR_TEST(cmath, rint) {
  CHECK_SAME(hs::rint(2.5), 2.0);
  CHECK_SAME(hs::rint(3.5), 4.0);
  CHECK_SAME(hs::rint(-2.5), -2.0);
  CHECK_SAME(hs::rint(-0.5), -0.0);
  CHECK_SAME(hs::rint(0.5000000000000001), 1.0);
  CHECK_SAME(hs::rint(4503599627370495.5), 4503599627370496.0);
  CHECK_SAME(hs::rint(-1e300), -1e300);
  CHECK_SAME(hs::rint(-inf), -inf);
  CHECK_SAME(hs::rint(not_a_number), not_a_number);
  CHECK_SAME(hs::rintf(1.5F), 2.0F);
  CHECK_SAME(hs::rintl(1.5L), 2.0L);
}
CONSTEXPR_TEST(cmath, nearbyint) {
  CHECK_SAME(hs::nearbyint(-4.5), -4.0);
  CHECK_SAME(hs::nearbyint(-0.0), -0.0);
  CHECK_SAME(hs::nearbyintf(5.5F), 6.0F);
  CHECK_SAME(hs::nearbyintl(-5.5L), -6.0L);
}
CONSTEXPR_TEST(cmath, lrint) {
  CHECK_EQ(hs::lrint(2.5), 2L);
  CHECK_EQ(hs::lrint(-3.5), -4L);
  CHECK_EQ(hs::lrintf(0.75F), 1L);
  CHECK_EQ(hs::lrintl(-0.75L), -1L);
  CHECK_EQ(hs::llrint(9007199254740991.0), 9007199254740991LL);
  CHECK_EQ(hs::llrint(-9223372036854775808.0), -9223372036854775807LL - 1);
  CHECK_EQ(hs::llrintf(2.5F), 2LL);
  CHECK_EQ(hs::llrintl(3.5L), 4LL);
}
CONSTEXPR_TEST(cmath, lround) {
  CHECK_EQ(hs::lround(2.5), 3L);
  CHECK_EQ(hs::lround(-2.5), -3L);
  CHECK_EQ(hs::lround(0.49999999999999994), 0L);
  CHECK_EQ(hs::lroundf(0.5F), 1L);
  CHECK_EQ(hs::lroundl(-0.5L), -1L);
  CHECK_EQ(hs::llround(4503599627370495.5), 4503599627370496LL);
  CHECK_EQ(hs::llroundf(-1.5F), -2LL);
  CHECK_EQ(hs::llroundl(1.25L), 1LL);
}

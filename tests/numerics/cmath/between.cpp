#include "same_number.hpp"

#include <headstart/cmath.hpp>

CONSTEXPR_TEST(cmath, fma) {
  CHECK_SAME(hs::fma(2.0, 3.0, 4.0), 10.0);
  // The square is 1 + 2^-51 + 2^-104, and a double loses the last part.
  CHECK_SAME(hs::fma(0x1.0000000000001p+0, 0x1.0000000000001p+0,
                     -0x1.0000000000002p+0),
             0x1p-104);
  // The sum is a little more than the middle between two numbers.
  CHECK_SAME(hs::fma(0x1p+0, 0x1.0000000000001p+0, 0x1.0000000000001p-53),
             0x1.0000000000002p+0);
  CHECK_SAME(hs::fma(1e-300, 1e-300, 1.0), 1.0);
  CHECK_SAME(hs::fma(1e-300, -1e-300, 0x1p-1022), 0x1p-1022);
  CHECK_SAME(hs::fma(1e200, 1e200, -inf), -inf);
  CHECK_SAME(hs::fma(1e200, 1e200, -1e300), inf);
  CHECK_SAME(hs::fma(5e-324, 0.5, 5e-324), 1e-323);
}
// The product is in the middle between two numbers, and the smallest number
// decides.
CONSTEXPR_TEST(cmath, fma_far_apart) {
  CHECK_EQ(hs::fma(0x1.0000004p+0, 0x1.0000002p+0, 5e-324),
           0x1.0000006000001p+0);
  CHECK_EQ(hs::fma(0x1.0000004p+0, 0x1.0000002p+0, 0.0), 0x1.0000006p+0);
  CHECK_EQ(hs::fma(0x1.0000004p+0, 0x1.0000002p+0, -5e-324), 0x1.0000006p+0);
}
CONSTEXPR_TEST(cmath, fma_special) {
  CHECK_SAME(hs::fma(1.0, 1.0, -1.0), 0.0);
  CHECK_SAME(hs::fma(-0.0, 1.0, -0.0), -0.0);
  CHECK_SAME(hs::fma(0.0, 1.0, -0.0), 0.0);
  CHECK_SAME(hs::fma(0.0, inf, 1.0), not_a_number);
  CHECK_SAME(hs::fma(inf, 1.0, -inf), not_a_number);
  CHECK_SAME(hs::fma(inf, -1.0, -inf), -inf);
  CHECK_SAME(hs::fma(1.0, 1.0, inf), inf);
  CHECK_SAME(hs::fma(1.0, not_a_number, 1.0), not_a_number);
  CHECK_SAME(hs::fmaf(0x1.001p+0F, 0x1.001p+0F, -1.0F), 0x1.0008p-11F);
  CHECK_SAME(hs::fmal(2.0L, 3.0L, 4.0L), 10.0L);
}
CONSTEXPR_TEST(cmath, lerp) {
  CHECK_SAME(hs::lerp(1.0, 3.0, 0.5), 2.0);
  CHECK_SAME(hs::lerp(1.0, 3.0, 0.0), 1.0);
  CHECK_SAME(hs::lerp(0.1, 0.7, 1.0), 0.7);
  CHECK_SAME(hs::lerp(1.0, 3.0, 2.0), 5.0);
  CHECK_SAME(hs::lerp(3.0, 1.0, -1.0), 5.0);
  CHECK_SAME(hs::lerp(-1e308, 1e308, 0.5), 0.0);
  CHECK_SAME(hs::lerp(5.0, 5.0, 1e300), 5.0);
  CHECK_SAME(hs::lerp(1.0, 2.0, inf), inf);
  CHECK_SAME(hs::lerp(1.0F, 2.0F, 0.5F), 1.5F);
  CHECK_SAME(hs::lerp(1.0L, 2.0L, 0.5L), 1.5L);
  CHECK_SAME(hs::lerp(1, 2.0F, 0.5F), 1.5);
}
// GCC 10 and 11 refuse to compare a NaN in a constant.
#if HEADSTART_GCC == 10 || HEADSTART_GCC == 11
TEST(cmath, lerp_from_nan) {
#else
CONSTEXPR_TEST(cmath, lerp_from_nan) {
#endif
  CHECK_SAME(hs::lerp(not_a_number, 5.0, 1.0), 5.0);
}
// The difference between the ends is a NaN. Only Visual Studio works out one in
// a constant.
#if HEADSTART_MSVC
CONSTEXPR_TEST(cmath, lerp_through_nan) {
#else
TEST(cmath, lerp_through_nan) {
#endif
  CHECK_SAME(hs::lerp(inf, inf, 0.5), inf);
  CHECK_SAME(hs::lerp(-inf, -inf, 2.0), -inf);
}

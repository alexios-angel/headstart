#include "same_number.hpp"

#include <headstart/cmath.hpp>

CONSTEXPR_TEST(cmath, fmod) {
  CHECK_SAME(hs::fmod(5.5, 2.0), 1.5);
  CHECK_SAME(hs::fmod(-5.5, 2.0), -1.5);
  CHECK_SAME(hs::fmod(5.5, -2.0), 1.5);
  CHECK_SAME(hs::fmod(-6.0, 2.0), -0.0);
  CHECK_SAME(hs::fmod(1.0, 3.0), 1.0);
  CHECK_SAME(hs::fmod(1e300, 7.0), 1.0);
  CHECK_SAME(hs::fmod(1.7976931348623157e308, 5e-324), 0.0);
  CHECK_SAME(hs::fmod(1e-310, 3e-320), 4.125e-321);
  CHECK_SAME(hs::fmod(-0.0, 1.0), -0.0);
  CHECK_SAME(hs::fmod(1.0, inf), 1.0);
  CHECK_SAME(hs::fmod(inf, 1.0), not_a_number);
  CHECK_SAME(hs::fmod(1.0, 0.0), not_a_number);
  CHECK_SAME(hs::fmod(1.0, not_a_number), not_a_number);
  CHECK_SAME(hs::fmodf(1e10F, 7.0F), 4.0F);
  CHECK_SAME(hs::fmodl(1e10L, 7.0L), 4.0L);
}
CONSTEXPR_TEST(cmath, remainder) {
  CHECK_SAME(hs::remainder(5.5, 2.0), -0.5);
  CHECK_SAME(hs::remainder(-5.5, 2.0), 0.5);
  CHECK_SAME(hs::remainder(5.0, 2.0), 1.0);
  CHECK_SAME(hs::remainder(7.0, 2.0), -1.0);
  CHECK_SAME(hs::remainder(-4.0, 2.0), -0.0);
  CHECK_SAME(hs::remainder(1.0, 1.7976931348623157e308), 1.0);
  CHECK_SAME(hs::remainder(0x1.fffffffffffffp+1023, -0x1.e42d130773b76p+1023),
             0x1.bd2ecf88c4890p+1019);
  CHECK_SAME(hs::remainder(1.0, inf), 1.0);
  CHECK_SAME(hs::remainder(-inf, 1.0), not_a_number);
  CHECK_SAME(hs::remainder(1.0, 0.0), not_a_number);
  CHECK_SAME(hs::remainder(not_a_number, 1.0), not_a_number);
  CHECK_SAME(hs::remainderf(8.0F, 3.0F), -1.0F);
  CHECK_SAME(hs::remainderl(8.0L, 3.0L), -1.0L);
}
// The last three bits of the whole number are kept, and its sign.
CONSTEXPR_TEST(cmath, remquo) {
  int bits = 99;
  CHECK_SAME(hs::remquo(29.0, 3.0, &bits), -1.0);
  CHECK_EQ(bits, 10 % 8);
  CHECK_SAME(hs::remquo(-29.0, 3.0, &bits), 1.0);
  CHECK_EQ(bits, -(10 % 8));
  CHECK_SAME(hs::remquo(7.0, -2.0, &bits), -1.0);
  CHECK_EQ(bits, -4);
  CHECK_SAME(hs::remquo(-1.0, -4.0, &bits), -1.0);
  CHECK_EQ(bits, 0);
  CHECK_SAME(hs::remquo(inf, 1.0, &bits), not_a_number);
  CHECK_SAME(hs::remquof(10.0F, 4.0F, &bits), 2.0F);
  CHECK_EQ(bits, 2);
  CHECK_SAME(hs::remquol(14.0L, 4.0L, &bits), -2.0L);
  CHECK_EQ(bits, 4);
}

#include "same_number.hpp"

#include <headstart/cmath.hpp>

// The values are those of GNU MPFR, which returns the nearest number.
CONSTEXPR_TEST(cmath, erf) {
  CHECK_EQ(hs::erf(0.5), 0x1.0a7ef5c18edd2p-1);
  CHECK_EQ(hs::erf(-1.0), -0x1.af767a741088bp-1);
  CHECK_EQ(hs::erf(3.0), 0x1.fffd1ac4135f9p-1);
  CHECK_EQ(hs::erf(1e-300), 0x1.82e6d98711d3ap-997);
  CHECK_EQ(hs::erff(0.1F), 0x1.cca5eap-4F);
  CHECK_EQ(hs::erfl(0.125L), 0x1.1f5e1a35c3b89742db5924f83cf0a8p-3L);
}
CONSTEXPR_TEST(cmath, erf_special) {
  CHECK_SAME(hs::erf(0.0), 0.0);
  CHECK_SAME(hs::erf(-0.0), -0.0);
  CHECK_SAME(hs::erf(inf), 1.0);
  CHECK_SAME(hs::erf(-inf), -1.0);
  CHECK_SAME(hs::erf(not_a_number), not_a_number);
  CHECK_SAME(hs::erf(-30.0), -1.0);
}
CONSTEXPR_TEST(cmath, erfc) {
  CHECK_EQ(hs::erfc(0.5), 0x1.eb02147ce245cp-2);
  CHECK_EQ(hs::erfc(-1.0), 0x1.d7bb3d3a08445p+0);
  CHECK_EQ(hs::erfc(3.0), 0x1.729df6503422ap-16);
  CHECK_EQ(hs::erfc(10.0), 0x1.7d8a7f2a8a2dp-149);
  CHECK_EQ(hs::erfc(27.0), 0x1.9e0fp-1058);
  CHECK_EQ(hs::erfcf(0.1F), 0x1.c66b42p-1F);
  CHECK_EQ(hs::erfcl(0.125L), 0x1.b82879728f11da2f4929b6c1f0c3d6p-1L);
}
CONSTEXPR_TEST(cmath, erfc_special) {
  CHECK_SAME(hs::erfc(-0.0), 1.0);
  CHECK_SAME(hs::erfc(inf), 0.0);
  CHECK_SAME(hs::erfc(-inf), 2.0);
  CHECK_SAME(hs::erfc(not_a_number), not_a_number);
  CHECK_SAME(hs::erfc(28.0), 0.0);
  CHECK_SAME(hs::erfc(-30.0), 2.0);
}
CONSTEXPR_TEST(cmath, tgamma) {
  CHECK_EQ(hs::tgamma(5.0), 0x1.8p+4);
  CHECK_EQ(hs::tgamma(0.5), 0x1.c5bf891b4ef6bp+0);
  CHECK_EQ(hs::tgamma(-1.5), 0x1.2e7fb0bcdf4f2p+1);
  CHECK_EQ(hs::tgamma(-1.25), 0x1.f5ee4121b237ap+1);
  CHECK_EQ(hs::tgamma(-2.75), -0x1.0126c7a2df451p+0);
  CHECK_EQ(hs::tgamma(170.5), 0x1.9589f849167a8p+1015);
  CHECK_EQ(hs::tgamma(1e-300), 0x1.7e43c8800759bp+996);
  CHECK_EQ(hs::tgammaf(3.5F), 0x1.a9639p+1F);
  CHECK_EQ(hs::tgammal(3.5L), 0x1.a96390899a073fd227754cec87dda5p+1L);
}
CONSTEXPR_TEST(cmath, tgamma_special) {
  CHECK_SAME(hs::tgamma(0.0), inf);
  CHECK_SAME(hs::tgamma(-0.0), -inf);
  CHECK_SAME(hs::tgamma(-1.0), not_a_number);
  CHECK_SAME(hs::tgamma(-1e300), not_a_number);
  CHECK_SAME(hs::tgamma(-inf), not_a_number);
  CHECK_SAME(hs::tgamma(inf), inf);
  CHECK_SAME(hs::tgamma(not_a_number), not_a_number);
  CHECK_SAME(hs::tgamma(172.0), inf);
  CHECK_SAME(hs::tgamma(-200.5), -0.0);
  CHECK_SAME(hs::tgamma(1.0), 1.0);
}
CONSTEXPR_TEST(cmath, lgamma) {
  CHECK_EQ(hs::lgamma(5.0), 0x1.96ca77c922cf9p+1);
  CHECK_EQ(hs::lgamma(0.5), 0x1.250d048e7a1bdp-1);
  CHECK_EQ(hs::lgamma(-1.5), 0x1.b858151820f86p-1);
  CHECK_EQ(hs::lgamma(-1.25), 0x1.5dce78ceba7e9p+0);
  CHECK_EQ(hs::lgamma(1e300), 0x1.017f38e7a1ab5p+1006);
  CHECK_EQ(hs::lgamma(1e-300), 0x1.5963447f87fb5p+9);
  CHECK_EQ(hs::lgamma(1.0000001), -0x1.efd30c8e518b9p-25);
  CHECK_EQ(hs::lgamma(-2.4570247382208006), 0x1.0323b6d1fe86dp-54);
  CHECK_EQ(hs::lgammaf(3.5F), 0x1.337302p+0F);
  CHECK_EQ(hs::lgammal(3.5L), 0x1.3373018970a35b81d5b0cdd842db6fp+0L);
}
CONSTEXPR_TEST(cmath, lgamma_special) {
  CHECK_SAME(hs::lgamma(1.0), 0.0);
  CHECK_SAME(hs::lgamma(2.0), 0.0);
  CHECK_SAME(hs::lgamma(0.0), inf);
  CHECK_SAME(hs::lgamma(-0.0), inf);
  CHECK_SAME(hs::lgamma(-3.0), inf);
  CHECK_SAME(hs::lgamma(inf), inf);
  CHECK_SAME(hs::lgamma(-inf), inf);
  CHECK_SAME(hs::lgamma(not_a_number), not_a_number);
  CHECK_SAME(hs::lgamma(1e306), inf);
}

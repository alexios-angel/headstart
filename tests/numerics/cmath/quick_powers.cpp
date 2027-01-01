#include "quick_ways.hpp"

// The quick ways of exp2, expm1, sinh, cosh and tanh.

// Results that are so close to the middle between two numbers that the first
// quick way can't say which one is nearer, and then those that the second one
// has to leave to the exact way.
CONSTEXPR_TEST(cmath, exp2_near_the_middle) {
  CHECK_SAME(hs::exp2(unknown(-0x1.b29da4fdf9484p+3)), 0x1.561881c374f88p-14);
  CHECK_SAME(hs::exp2(unknown(-0x1.e6bdd2e0b7bf8p+2)), 0x1.508c068aa6be2p-8);
  CHECK_SAME(hs::exp2(unknown(-0x1.021b4a949fdccp+4)), 0x1.d357bbcd10b1dp-17);
  CHECK_SAME(hs::exp2(unknown(0x1.0a2ef39382f54p+4)), 0x1.8df491d028c47p+16);
  CHECK_SAME(hs::exp2(unknown(-0x1.3d8f9cd6cd81p+1)), 0x1.6eda24295bad3p-3);
  CHECK_SAME(hs::exp2(unknown(0x1.ba03dadeb44a8p+3)), 0x1.c1bf4a45bb8c3p+13);
}
CONSTEXPR_TEST(cmath, expm1_near_the_middle) {
  CHECK_SAME(hs::expm1(unknown(0x1.9393278e9ce4p-2)), 0x1.eeaa9778ea18ep-2);
  CHECK_SAME(hs::expm1(unknown(0x1.1cd56e0e5a19ap+4)), 0x1.9b0138abf8cbep+25);
  CHECK_SAME(hs::expm1(unknown(0x1.847b89a67818p+3)), 0x1.6dad4d35fd537p+17);
}
CONSTEXPR_TEST(cmath, sinh_near_the_middle) {
  CHECK_SAME(hs::sinh(unknown(0x1.b61fa562841c8p+2)), 0x1.d5e8000968b72p+8);
  CHECK_SAME(hs::sinh(unknown(0x1.404bf719f64cp+3)), 0x1.5b5ead69c3acbp+13);
  CHECK_SAME(hs::sinh(unknown(0x1.508e8c25d7f1p+1)), 0x1.b95d3e9641b04p+2);
}
CONSTEXPR_TEST(cmath, cosh_near_the_middle) {
  CHECK_SAME(hs::cosh(unknown(-0x1.b7b80e18cd33p+1)), 0x1.f12b51c4f76f8p+3);
  CHECK_SAME(hs::cosh(unknown(0x1.04eb986efa51p+4)), 0x1.70d21ba05800ep+22);
  CHECK_SAME(hs::cosh(unknown(-0x1.b746e9070424p-1)), 0x1.6424ea198291bp+0);
  CHECK_SAME(hs::cosh(unknown(0x1.0796f9c0e2f8p+3)), 0x1.d85bc4aaef7cp+10);
  CHECK_SAME(hs::cosh(unknown(-0x1.a19d9c55920dbp+3)), 0x1.c66b0afc9e644p+17);
  CHECK_SAME(hs::cosh(unknown(-0x1.c8f597131e63ap+2)), 0x1.3b5aa171db4b5p+9);
}
CONSTEXPR_TEST(cmath, tanh_near_the_middle) {
  CHECK_SAME(hs::tanh(unknown(-0x1.1a51aea867258p+4)), -0x1.ffffffffffff8p-1);
  CHECK_SAME(hs::tanh(unknown(0x1.a4a62547da8p-7)), 0x1.a4a03b0ed0feep-7);
  CHECK_SAME(hs::tanh(unknown(-0x1.cb4067001f898p+3)), -0x1.fffffffffe7eap-1);
}

// Where a way begins or ends, and the smallest and largest numbers.
CONSTEXPR_TEST(cmath, exp2_at_its_limits) {
  CHECK_SAME(hs::exp2(unknown(-0x1.df00000000001p+9)), 0x1.ffffffffffd3ap-959);
  CHECK_SAME(hs::exp2(unknown(-958.0)), 0x1p-958);
  CHECK_SAME(hs::exp2(unknown(0x1.defffffffffffp+9)), 0x1.ffffffffffd3ap+957);
  CHECK_SAME(hs::exp2(unknown(958.0)), 0x1p+958);
  CHECK_SAME(hs::exp2(unknown(0x1.fffffffffffffp+9)), 0x1.ffffffffffd3ap+1023);
  CHECK_SAME(hs::exp2(unknown(0x1p+10)), inf);
  CHECK_SAME(hs::exp2(unknown(-0x1.ff00000000001p+9)), 0x0.ffffffffffe9dp-1022);
  CHECK_SAME(hs::exp2(unknown(-0x1.ffp+9)), 0x1p-1022);
  CHECK_SAME(hs::exp2(unknown(-0x1.0cc0000000001p+10)), 0.0);
  CHECK_SAME(hs::exp2(unknown(-0x1.0ccp+10)), 0.0);
  CHECK_SAME(hs::exp2(unknown(0x1.fffffffffffffp-55)), 1.0);
  CHECK_SAME(hs::exp2(unknown(0x1p-54)), 1.0);
  CHECK_SAME(hs::exp2(unknown(-0x1.0000000000001p-54)), 1.0);
  CHECK_SAME(hs::exp2(unknown(-0x1p-54)), 1.0);
  CHECK_SAME(hs::exp2(unknown(0x0.0000000000001p-1022)), 1.0);
  CHECK_SAME(hs::exp2(unknown(0x1p-1022)), 1.0);
  CHECK_SAME(hs::exp2(unknown(0x1.fffffffffffffp+1023)), inf);
  CHECK_SAME(hs::exp2(unknown(0x1p-1)), 0x1.6a09e667f3bcdp+0);
  CHECK_SAME(hs::exp2(unknown(24.0)), 0x1p+24);
  CHECK_SAME(hs::exp2(unknown(0x1.13p+10)), inf);
  CHECK_SAME(hs::exp2(unknown(-0x1.13p+10)), 0.0);
}
CONSTEXPR_TEST(cmath, expm1_at_its_limits) {
  CHECK_SAME(hs::expm1(unknown(0x1.fffffffffffffp-56)), 0x1.fffffffffffffp-56);
  CHECK_SAME(hs::expm1(unknown(0x1p-55)), 0x1p-55);
  CHECK_SAME(hs::expm1(unknown(-0x1.0000000000001p-55)),
             -0x1.0000000000001p-55);
  CHECK_SAME(hs::expm1(unknown(-0x1p-55)), -0x1p-55);
  CHECK_SAME(hs::expm1(unknown(0x1.fffffffffffffp-6)), 0x1.040ac0224fd93p-5);
  CHECK_SAME(hs::expm1(unknown(0x1p-5)), 0x1.040ac0224fd93p-5);
  CHECK_SAME(hs::expm1(unknown(-0x1.0000000000001p-5)), -0x1.f8152aee9451p-6);
  CHECK_SAME(hs::expm1(unknown(-0x1p-5)), -0x1.f8152aee9450ep-6);
  CHECK_SAME(hs::expm1(unknown(0x1.4bfffffffffffp+9)), 0x1.ee63f6715859cp+957);
  CHECK_SAME(hs::expm1(unknown(664.0)), 0x1.ee63f67158979p+957);
  CHECK_SAME(hs::expm1(unknown(-0x1.4c00000000001p+9)), -1.0);
  CHECK_SAME(hs::expm1(unknown(-664.0)), -1.0);
  CHECK_SAME(hs::expm1(unknown(0x1.62e42fefa39eep+9)), 0x1.ffffffffffb2ap+1023);
  CHECK_SAME(hs::expm1(unknown(0x1.62e42fefa39efp+9)), 0x1.fffffffffff2ap+1023);
  CHECK_SAME(hs::expm1(unknown(-0x1.2b708872320e3p+5)), -1.0);
  CHECK_SAME(hs::expm1(unknown(-0x1.2b708872320e2p+5)), -1.0);
  CHECK_SAME(hs::expm1(unknown(0x0.0000000000001p-1022)),
             0x0.0000000000001p-1022);
  CHECK_SAME(hs::expm1(unknown(0x1p-1022)), 0x1p-1022);
  CHECK_SAME(hs::expm1(unknown(0x1.fffffffffffffp+1023)), inf);
  CHECK_SAME(hs::expm1(unknown(1.0)), 0x1.b7e151628aed3p+0);
  CHECK_SAME(hs::expm1(unknown(-1.0)), -0x1.43a54e4e98864p-1);
  CHECK_SAME(hs::expm1(unknown(0x1.13p+10)), inf);
  CHECK_SAME(hs::expm1(unknown(-0x1.13p+10)), -1.0);
}
CONSTEXPR_TEST(cmath, sinh_at_its_limits) {
  CHECK_SAME(hs::sinh(unknown(0x1.fffffffffffffp-28)), 0x1.fffffffffffffp-28);
  CHECK_SAME(hs::sinh(unknown(0x1p-27)), 0x1p-27);
  CHECK_SAME(hs::sinh(unknown(0x1.fffffffffffffp-6)), 0x1.000aaacccd00dp-5);
  CHECK_SAME(hs::sinh(unknown(0x1p-5)), 0x1.000aaacccd00dp-5);
  CHECK_SAME(hs::sinh(unknown(0x1.4bfffffffffffp+9)), 0x1.ee63f6715859cp+956);
  CHECK_SAME(hs::sinh(unknown(664.0)), 0x1.ee63f67158979p+956);
  CHECK_SAME(hs::sinh(unknown(0x1.633ce8fb9f87cp+9)), 0x1.ffffffffff93bp+1023);
  CHECK_SAME(hs::sinh(unknown(0x1.633ce8fb9f87dp+9)), 0x1.ffffffffffd3bp+1023);
  CHECK_SAME(hs::sinh(unknown(0x0.0000000000001p-1022)),
             0x0.0000000000001p-1022);
  CHECK_SAME(hs::sinh(unknown(0x1p-1022)), 0x1p-1022);
  CHECK_SAME(hs::sinh(unknown(0x1.fffffffffffffp+1023)), inf);
  CHECK_SAME(hs::sinh(unknown(-1.0)), -0x1.2cd9fc44eb982p+0);
  CHECK_SAME(hs::sinh(unknown(-711.0)), -inf);
}
CONSTEXPR_TEST(cmath, cosh_at_its_limits) {
  CHECK_SAME(hs::cosh(unknown(0x1.fffffffffffffp-28)), 1.0);
  CHECK_SAME(hs::cosh(unknown(0x1p-27)), 1.0);
  CHECK_SAME(hs::cosh(unknown(0x1.fffffffffffffp-27)), 1.0);
  CHECK_SAME(hs::cosh(unknown(0x1p-26)), 0x1.0000000000001p+0);
  CHECK_SAME(hs::cosh(unknown(0x1.4bfffffffffffp+9)), 0x1.ee63f6715859cp+956);
  CHECK_SAME(hs::cosh(unknown(664.0)), 0x1.ee63f67158979p+956);
  CHECK_SAME(hs::cosh(unknown(0x1.633ce8fb9f87cp+9)), 0x1.ffffffffff93bp+1023);
  CHECK_SAME(hs::cosh(unknown(0x1.633ce8fb9f87dp+9)), 0x1.ffffffffffd3bp+1023);
  CHECK_SAME(hs::cosh(unknown(0x0.0000000000001p-1022)), 1.0);
  CHECK_SAME(hs::cosh(unknown(0x1p-1022)), 1.0);
  CHECK_SAME(hs::cosh(unknown(0x1.fffffffffffffp+1023)), inf);
  CHECK_SAME(hs::cosh(unknown(-1.0)), 0x1.8b07551d9f55p+0);
  CHECK_SAME(hs::cosh(unknown(-711.0)), inf);
}
CONSTEXPR_TEST(cmath, tanh_at_its_limits) {
  CHECK_SAME(hs::tanh(unknown(0x1.fffffffffffffp-28)), 0x1.fffffffffffffp-28);
  CHECK_SAME(hs::tanh(unknown(0x1p-27)), 0x1p-27);
  CHECK_SAME(hs::tanh(unknown(0x1.fffffffffffffp-7)), 0x1.fff5559997df8p-7);
  CHECK_SAME(hs::tanh(unknown(0x1p-6)), 0x1.fff5559997df9p-7);
  CHECK_SAME(hs::tanh(unknown(0x1.30fc1931f09c9p+4)), 0x1.fffffffffffffp-1);
  CHECK_SAME(hs::tanh(unknown(0x1.30fc1931f09cap+4)), 1.0);
  CHECK_SAME(hs::tanh(unknown(0x1.dffffffffffffp+5)), 1.0);
  CHECK_SAME(hs::tanh(unknown(60.0)), 1.0);
  CHECK_SAME(hs::tanh(unknown(0x0.0000000000001p-1022)),
             0x0.0000000000001p-1022);
  CHECK_SAME(hs::tanh(unknown(0x1p-1022)), 0x1p-1022);
  CHECK_SAME(hs::tanh(unknown(0x1.fffffffffffffp+1023)), 1.0);
  CHECK_SAME(hs::tanh(unknown(-1.0)), -0x1.85efab514f394p-1);
  CHECK_SAME(hs::tanh(unknown(-61.0)), -1.0);
  CHECK_SAME(hs::tanh(unknown(0x1.13p+10)), 1.0);
}
CONSTEXPR_TEST(cmath, exp2_at_its_limits_for_float) {
  CHECK_SAME(hs::exp2(unknown(-0x1.df0002p+9F)), 0.0F);
  CHECK_SAME(hs::exp2(unknown(-958.0F)), 0.0F);
  CHECK_SAME(hs::exp2(unknown(0x1.defffep+9F)), float(inf));
  CHECK_SAME(hs::exp2(unknown(958.0F)), float(inf));
  CHECK_SAME(hs::exp2(unknown(0x1.fffffep+9F)), float(inf));
  CHECK_SAME(hs::exp2(unknown(0x1p+10F)), float(inf));
  CHECK_SAME(hs::exp2(unknown(-0x1.ff0002p+9F)), 0.0F);
  CHECK_SAME(hs::exp2(unknown(-0x1.ffp+9F)), 0.0F);
  CHECK_SAME(hs::exp2(unknown(-0x1.0cc002p+10F)), 0.0F);
  CHECK_SAME(hs::exp2(unknown(-0x1.0ccp+10F)), 0.0F);
  CHECK_SAME(hs::exp2(unknown(0x1.fffffep-55F)), 1.0F);
  CHECK_SAME(hs::exp2(unknown(0x1p-54F)), 1.0F);
  CHECK_SAME(hs::exp2(unknown(-0x1.000002p-54F)), 1.0F);
  CHECK_SAME(hs::exp2(unknown(-0x1p-54F)), 1.0F);
  CHECK_SAME(hs::exp2(unknown(0x1p-149F)), 1.0F);
  CHECK_SAME(hs::exp2(unknown(0x1p-126F)), 1.0F);
  CHECK_SAME(hs::exp2(unknown(0x1.fffffep+127F)), float(inf));
  CHECK_SAME(hs::exp2(unknown(0x1p-1F)), 0x1.6a09e6p+0F);
  CHECK_SAME(hs::exp2(unknown(128.0F)), float(inf));
  CHECK_SAME(hs::exp2(unknown(-126.0F)), 0x1p-126F);
  CHECK_SAME(hs::exp2(unknown(-150.0F)), 0.0F);
  CHECK_SAME(hs::exp2(unknown(-0x1.2bp+7F)), 0x1p-149F);
}
CONSTEXPR_TEST(cmath, expm1_at_its_limits_for_float) {
  CHECK_SAME(hs::expm1(unknown(0x1.fffffep-56F)), 0x1.fffffep-56F);
  CHECK_SAME(hs::expm1(unknown(0x1p-55F)), 0x1p-55F);
  CHECK_SAME(hs::expm1(unknown(-0x1.000002p-55F)), -0x1.000002p-55F);
  CHECK_SAME(hs::expm1(unknown(-0x1p-55F)), -0x1p-55F);
  CHECK_SAME(hs::expm1(unknown(0x1.fffffep-6F)), 0x1.040acp-5F);
  CHECK_SAME(hs::expm1(unknown(0x1p-5F)), 0x1.040acp-5F);
  CHECK_SAME(hs::expm1(unknown(-0x1.000002p-5F)), -0x1.f8152ep-6F);
  CHECK_SAME(hs::expm1(unknown(-0x1p-5F)), -0x1.f8152ap-6F);
  CHECK_SAME(hs::expm1(unknown(0x1.4bfffep+9F)), float(inf));
  CHECK_SAME(hs::expm1(unknown(664.0F)), float(inf));
  CHECK_SAME(hs::expm1(unknown(-0x1.4c0002p+9F)), -1.0F);
  CHECK_SAME(hs::expm1(unknown(-664.0F)), -1.0F);
  CHECK_SAME(hs::expm1(unknown(0x1.62e42ep+9F)), float(inf));
  CHECK_SAME(hs::expm1(unknown(0x1.62e43p+9F)), float(inf));
  CHECK_SAME(hs::expm1(unknown(-0x1.2b708ap+5F)), -1.0F);
  CHECK_SAME(hs::expm1(unknown(-0x1.2b7088p+5F)), -1.0F);
  CHECK_SAME(hs::expm1(unknown(0x1p-149F)), 0x1p-149F);
  CHECK_SAME(hs::expm1(unknown(0x1p-126F)), 0x1p-126F);
  CHECK_SAME(hs::expm1(unknown(0x1.fffffep+127F)), float(inf));
  CHECK_SAME(hs::expm1(unknown(1.0F)), 0x1.b7e152p+0F);
  CHECK_SAME(hs::expm1(unknown(0x1.62e43p+6F)), float(inf));
  CHECK_SAME(hs::expm1(unknown(89.0F)), float(inf));
  CHECK_SAME(hs::expm1(unknown(-18.0F)), -1.0F);
}
CONSTEXPR_TEST(cmath, sinh_at_its_limits_for_float) {
  CHECK_SAME(hs::sinh(unknown(0x1.fffffep-28F)), 0x1.fffffep-28F);
  CHECK_SAME(hs::sinh(unknown(0x1p-27F)), 0x1p-27F);
  CHECK_SAME(hs::sinh(unknown(0x1.fffffep-6F)), 0x1.000aaap-5F);
  CHECK_SAME(hs::sinh(unknown(0x1p-5F)), 0x1.000aaap-5F);
  CHECK_SAME(hs::sinh(unknown(0x1.4bfffep+9F)), float(inf));
  CHECK_SAME(hs::sinh(unknown(664.0F)), float(inf));
  CHECK_SAME(hs::sinh(unknown(0x1.633ce6p+9F)), float(inf));
  CHECK_SAME(hs::sinh(unknown(0x1.633ce8p+9F)), float(inf));
  CHECK_SAME(hs::sinh(unknown(0x1p-149F)), 0x1p-149F);
  CHECK_SAME(hs::sinh(unknown(0x1p-126F)), 0x1p-126F);
  CHECK_SAME(hs::sinh(unknown(0x1.fffffep+127F)), float(inf));
  CHECK_SAME(hs::sinh(unknown(-1.0F)), -0x1.2cd9fcp+0F);
  CHECK_SAME(hs::sinh(unknown(0x1.65a9f8p+6F)), 0x1.ffffd8p+127F);
  CHECK_SAME(hs::sinh(unknown(0x1.66p+6F)), float(inf));
}
CONSTEXPR_TEST(cmath, cosh_at_its_limits_for_float) {
  CHECK_SAME(hs::cosh(unknown(0x1.fffffep-28F)), 1.0F);
  CHECK_SAME(hs::cosh(unknown(0x1p-27F)), 1.0F);
  CHECK_SAME(hs::cosh(unknown(0x1.fffffep-27F)), 1.0F);
  CHECK_SAME(hs::cosh(unknown(0x1p-26F)), 1.0F);
  CHECK_SAME(hs::cosh(unknown(0x1.4bfffep+9F)), float(inf));
  CHECK_SAME(hs::cosh(unknown(664.0F)), float(inf));
  CHECK_SAME(hs::cosh(unknown(0x1.633ce6p+9F)), float(inf));
  CHECK_SAME(hs::cosh(unknown(0x1.633ce8p+9F)), float(inf));
  CHECK_SAME(hs::cosh(unknown(0x1p-149F)), 1.0F);
  CHECK_SAME(hs::cosh(unknown(0x1p-126F)), 1.0F);
  CHECK_SAME(hs::cosh(unknown(0x1.fffffep+127F)), float(inf));
  CHECK_SAME(hs::cosh(unknown(-1.0F)), 0x1.8b0756p+0F);
  CHECK_SAME(hs::cosh(unknown(0x1.65a9f8p+6F)), 0x1.ffffd8p+127F);
  CHECK_SAME(hs::cosh(unknown(0x1.66p+6F)), float(inf));
}
CONSTEXPR_TEST(cmath, tanh_at_its_limits_for_float) {
  CHECK_SAME(hs::tanh(unknown(0x1.fffffep-28F)), 0x1.fffffep-28F);
  CHECK_SAME(hs::tanh(unknown(0x1p-27F)), 0x1p-27F);
  CHECK_SAME(hs::tanh(unknown(0x1.fffffep-7F)), 0x1.fff554p-7F);
  CHECK_SAME(hs::tanh(unknown(0x1p-6F)), 0x1.fff556p-7F);
  CHECK_SAME(hs::tanh(unknown(0x1.30fc18p+4F)), 1.0F);
  CHECK_SAME(hs::tanh(unknown(0x1.30fc1ap+4F)), 1.0F);
  CHECK_SAME(hs::tanh(unknown(0x1.dffffep+5F)), 1.0F);
  CHECK_SAME(hs::tanh(unknown(60.0F)), 1.0F);
  CHECK_SAME(hs::tanh(unknown(0x1p-149F)), 0x1p-149F);
  CHECK_SAME(hs::tanh(unknown(0x1p-126F)), 0x1p-126F);
  CHECK_SAME(hs::tanh(unknown(0x1.fffffep+127F)), 1.0F);
  CHECK_SAME(hs::tanh(unknown(-1.0F)), -0x1.85efacp-1F);
  CHECK_SAME(hs::tanh(unknown(0x1.2051ecp+3F)), 0x1.fffffep-1F);
}

// Here a low part has less bits than elsewhere.
CONSTEXPR_TEST(cmath, exp2_near_the_smallest_normal_number) {
  CHECK_SAME(hs::exp2(unknown(-0x1.fe7fffffffffdp+9)), 0x1.0000000000429p-1021);
}
TEST(cmath, quick_ways_of_powers_agree_with_the_exact_ones) {
  using namespace hs::detail;
  const auto minus_exp2 = [](const auto &x) { return exp2_formula()(-x); };
  const auto minus_expm1 = [](const auto &x) { return expm1_formula()(-x); };
  compare_ways(exp2_formula(), exp2_formula(), -50, 59);
  compare_ways(minus_exp2, minus_exp2, -50, 59);
  compare_ways(WAY(fast_exp2<double>), exp2_formula(), -50, 59);
  compare_ways([](double x) { return fast_exp2(-x); }, minus_exp2, -50, 59);
  compare_ways(expm1_formula(), expm1_formula(), -50, 59);
  compare_ways(minus_expm1, minus_expm1, -50, 59);
}
TEST(cmath, quick_ways_of_sinh_cosh_and_tanh_agree_with_the_exact_ones) {
  using namespace hs::detail;
  compare_ways(sinh_formula(), sinh_formula(), -27, 36);
  compare_ways(cosh_formula(), cosh_formula(), -27, 36);
  compare_ways(WAY(fast_cosh<double>), cosh_formula(), -27, 36);
  compare_ways(tanh_formula(), tanh_formula(), -27, 32);
  // Each row of the table.
  for (int i = 0; i < 256; ++i) {
    CHECK(knows_its_error(WAY(fast_exp2<double>), exp2_formula(),
                          (i + 0.3) / 256));
    CHECK(knows_its_error(WAY(fast_cosh<double>), cosh_formula(),
                          (i + 0.3) * 0x1.62e42fefa39efp-9));
  }
}
// It once claimed too little.
TEST(cmath, expm1_knows_its_error) {
  using hs::detail::expm1_formula;
  CHECK(
      knows_its_error(expm1_formula(), expm1_formula(), -0x1.a972cabe2026bp+6));
}

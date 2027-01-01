#include "quick_ways.hpp"

// The quick ways of cbrt and hypot.

// Results that are so close to the middle between two numbers that the first
// quick way can't say which one is nearer, and then those that the second one
// has to leave to the exact way.
CONSTEXPR_TEST(cmath, cbrt_near_the_middle) {
  CHECK_SAME(hs::cbrt(unknown(0x1.e64c4c1a4e51p+5)), 0x1.f74901d84d64cp+1);
  CHECK_SAME(hs::cbrt(unknown(0x1.3b063795a81d8p+5)), 0x1.b3791c2bec622p+1);
  CHECK_SAME(hs::cbrt(unknown(0x1.843a46128604cp+4)), 0x1.7290df0a153bdp+1);
}
CONSTEXPR_TEST(cmath, hypot_near_the_middle) {
  CHECK_SAME(
      hs::hypot(unknown(-0x1.292237a6f4916p+5), unknown(-0x1.8d10f1325d2ap+3)),
      0x1.3946d294bca1fp+5);
  CHECK_SAME(
      hs::hypot(unknown(0x1.fbe89a41efa2p+3), unknown(-0x1.8644937ac40c5p+6)),
      0x1.8b65f6d50a579p+6);
  CHECK_SAME(
      hs::hypot(unknown(0x1.4446109ba8702p+6), unknown(-0x1.7c1574b6d3583p+5)),
      0x1.77dbb00c039e4p+6);
}

// Where a way begins or ends, and the smallest and largest numbers.
CONSTEXPR_TEST(cmath, cbrt_at_its_limits) {
  CHECK_SAME(hs::cbrt(unknown(0x1.fffffffffffffp-1001)),
             0x1.965fea53d6e3cp-334);
  CHECK_SAME(hs::cbrt(unknown(0x1p-1000)), 0x1.965fea53d6e3dp-334);
  CHECK_SAME(hs::cbrt(unknown(0x1.fffffffffffffp+1000)),
             0x1.965fea53d6e3cp+333);
  CHECK_SAME(hs::cbrt(unknown(0x1p+1001)), 0x1.965fea53d6e3dp+333);
  CHECK_SAME(hs::cbrt(unknown(0x0.0000000000001p-1022)), 0x1p-358);
  CHECK_SAME(hs::cbrt(unknown(0x1p-1022)), 0x1.428a2f98d728bp-341);
  CHECK_SAME(hs::cbrt(unknown(0x1.fffffffffffffp+1023)),
             0x1.428a2f98d728bp+341);
  CHECK_SAME(hs::cbrt(unknown(-8.0)), -2.0);
  CHECK_SAME(hs::cbrt(unknown(27.0)), 3.0);
  CHECK_SAME(hs::cbrt(unknown(-2.0)), -0x1.428a2f98d728bp+0);
}
CONSTEXPR_TEST(cmath, hypot_at_its_limits) {
  CHECK_SAME(hs::hypot(unknown(3.0), unknown(4.0)), 5.0);
  CHECK_SAME(hs::hypot(unknown(0x0.0000000000001p-1022),
                       unknown(0x0.0000000000001p-1022)),
             0x0.0000000000001p-1022);
  CHECK_SAME(hs::hypot(unknown(0x1p-450), unknown(0x1p-460)),
             0x1.000007ffffep-450);
  CHECK_SAME(hs::hypot(unknown(0x1p-451), unknown(0x1p-451)),
             0x1.6a09e667f3bcdp-451);
  // The squares of such small numbers aren't exact in a double.
  CHECK_SAME(hs::hypot(unknown(0x1.23456789abcdep-520),
                       unknown(0x1.fedcba9876543p-521)),
             0x1.83681a3bcdfb8p-520);
  CHECK_SAME(hs::hypot(unknown(0x1.fedcba9876543p-500),
                       unknown(-0x1.23456789abcdep-501)),
             0x1.099b960cbe073p-499);
  CHECK_SAME(hs::hypot(unknown(0x1p+499), unknown(0x1p+499)),
             0x1.6a09e667f3bcdp+499);
  CHECK_SAME(hs::hypot(unknown(0x1p+500), unknown(1.0)), 0x1p+500);
  CHECK_SAME(hs::hypot(unknown(0x1p+1023), unknown(0x1p+1023)),
             0x1.6a09e667f3bcdp+1023);
  CHECK_SAME(hs::hypot(unknown(1.0), unknown(0x1p-26)), 1.0);
  CHECK_SAME(hs::hypot(unknown(1.0), unknown(0x1p-27)), 1.0);
  CHECK_SAME(hs::hypot(unknown(0x1.7e43c8800759cp+996),
                       unknown(-0x1.56e1fc2f8f359p-997)),
             0x1.7e43c8800759cp+996);
  CHECK_SAME(hs::hypot(unknown(0x1.6a09e6cp+26), unknown(0x1.6a09e64p+26)),
             0x1.0000001101229p+27);
}
CONSTEXPR_TEST(cmath, cbrt_at_its_limits_for_float) {
  CHECK_SAME(hs::cbrt(unknown(0x1p-149F)), 0x1.428a3p-50F);
  CHECK_SAME(hs::cbrt(unknown(0x1p-126F)), 0x1p-42F);
  CHECK_SAME(hs::cbrt(unknown(0x1.fffffep+127F)), 0x1.965feap+42F);
  CHECK_SAME(hs::cbrt(unknown(-8.0F)), -2.0F);
  CHECK_SAME(hs::cbrt(unknown(27.0F)), 3.0F);
  CHECK_SAME(hs::cbrt(unknown(-2.0F)), -0x1.428a3p+0F);
}
CONSTEXPR_TEST(cmath, hypot_at_its_limits_for_float) {
  CHECK_SAME(hs::hypot(unknown(3.0F), unknown(4.0F)), 5.0F);
  CHECK_SAME(hs::hypot(unknown(1.0F), unknown(0x1p-26F)), 1.0F);
  CHECK_SAME(hs::hypot(unknown(1.0F), unknown(0x1p-27F)), 1.0F);
  CHECK_SAME(hs::hypot(unknown(0x1.6a09e6p+26F), unknown(0x1.6a09e6p+26F)),
             0x1p+27F);
}

TEST(cmath, quick_ways_of_roots_agree_with_the_exact_ones) {
  using namespace hs::detail;
  const auto exact = [](const auto &x, const auto &y) {
    return hypot_formula()(x, y, wide_float<4>());
  };
  compare_ways(cbrt_formula(), cbrt_formula(), -1000, 2001);
  compare_ways(WAY(fast_hypot<double>), exact, -30, 60, 1.7);
  compare_ways(WAY(fast_hypot<double>), exact, -449, 40,
               0x1.123456789abcdp-430);
  compare_ways(WAY(fast_hypot<double>), exact, 460, 39, 0x1.123456789abcdp+480);
}

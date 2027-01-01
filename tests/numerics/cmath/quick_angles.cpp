#include "quick_ways.hpp"

// The quick ways of tan, asin, acos, atan and atan2.

// Results that are so close to the middle between two numbers that the first
// quick way can't say which one is nearer, and then those that the second one
// has to leave to the exact way.
CONSTEXPR_TEST(cmath, tan_near_the_middle) {
  CHECK_SAME(hs::tan(unknown(-0x1.387545fb8613ap+5)), -0x1.286b7919ccf2p+2);
  CHECK_SAME(hs::tan(unknown(0x1.2bb5dfd6da95ep+6)), -0x1.04790cfd01a7ep-1);
  CHECK_SAME(hs::tan(unknown(-0x1.5eb18b09d429p+2)), 0x1.097e1c1a755f6p+0);
}
CONSTEXPR_TEST(cmath, asin_near_the_middle) {
  CHECK_SAME(hs::asin(unknown(0x1.61facc76d5fep-3)), 0x1.63c42b3d18622p-3);
  CHECK_SAME(hs::asin(unknown(-0x1.73c0ce1ddc54p-5)), -0x1.73e17fecd1559p-5);
  CHECK_SAME(hs::asin(unknown(-0x1.55f8522caf558p-2)), -0x1.5cab19facadc2p-2);
  CHECK_SAME(hs::asin(unknown(-0x1.ad559094e8b78p-2)), -0x1.bb06c27b4026dp-2);
  CHECK_SAME(hs::asin(unknown(0x1.ed996779b442cp-1)), 0x1.4d4868a594e33p+0);
  CHECK_SAME(hs::asin(unknown(0x1.ad00a6acp-20)), 0x1.ad00a6ac00c8dp-20);
}
CONSTEXPR_TEST(cmath, acos_near_the_middle) {
  CHECK_SAME(hs::acos(unknown(0x1.674065e7f0584p-1)), 0x1.960ce8596ca49p-1);
  CHECK_SAME(hs::acos(unknown(0x1.ff2a1792b1d84p-1)), 0x1.d41524bc5c1a9p-5);
  CHECK_SAME(hs::acos(unknown(-0x1.388d7b92b86ep-4)), 0x1.a5ad6aa5e4728p+0);
  CHECK_SAME(hs::acos(unknown(0x1.dc8047723d014p-1)), 0x1.7f8e72a87bdbbp-2);
  CHECK_SAME(hs::acos(unknown(-0x1.5fb525a2f6ep-8)), 0x1.937f6ad88a1dap+0);
  CHECK_SAME(hs::acos(unknown(0x1.f567818e578b8p-3)), 0x1.52cdff2bcd14p+0);
}
CONSTEXPR_TEST(cmath, atan_near_the_middle) {
  CHECK_SAME(hs::atan(unknown(0x1.5587b165609f6p+6)), 0x1.8f202f7e86aa4p+0);
  CHECK_SAME(hs::atan(unknown(0x1.75b375c6bc308p+5)), 0x1.8ca4f61126c55p+0);
  CHECK_SAME(hs::atan(unknown(0x1.807c41fa92128p+6)), 0x1.8f75ed85395acp+0);
  CHECK_SAME(hs::atan(unknown(-0x1.12d308cf803fcp+4)), -0x1.833c91c82c8c5p+0);
  CHECK_SAME(hs::atan(unknown(-0x1.81e5c89bb5cf3p+6)), -0x1.8f786c324824ap+0);
  CHECK_SAME(hs::atan(unknown(-0x1.bb0b2aa30c2edp+5)), -0x1.8d8075758b5bep+0);
}
CONSTEXPR_TEST(cmath, atan2_near_the_middle) {
  CHECK_SAME(
      hs::atan2(unknown(0x1.41577765eeep-3), unknown(0x1.86af8f8978a2ep+6)),
      0x1.a51f8098ce8a2p-10);
  CHECK_SAME(
      hs::atan2(unknown(0x1.633276e5b294p+1), unknown(0x1.370be0c43819ep+6)),
      0x1.24369ae521247p-5);
  CHECK_SAME(
      hs::atan2(unknown(0x1.116c85f5789p+1), unknown(0x1.27fac179c4fb8p+6)),
      0x1.d8d9d3c60115dp-6);
  CHECK_SAME(
      hs::atan2(unknown(0x1.4215d8a12e0bcp+5), unknown(-0x1.12d308cf803fcp+4)),
      0x1.f95b49700b579p+0);
  CHECK_SAME(
      hs::atan2(unknown(-0x1.81e5c89bb5cf3p+6), unknown(0x1.629029bba8c62p+6)),
      -0x1.a7c70aa539e96p-1);
  CHECK_SAME(
      hs::atan2(unknown(-0x1.bb0b2aa30c2edp+5), unknown(-0x1.46f6d0cb41022p+5)),
      -0x1.1a70e361cf21bp+1);
}

// Where a way begins or ends, and the smallest and largest numbers.
CONSTEXPR_TEST(cmath, tan_at_its_limits) {
  CHECK_SAME(hs::tan(unknown(0x1.fffffffffffffp-28)), 0x1.fffffffffffffp-28);
  CHECK_SAME(hs::tan(unknown(0x1p-27)), 0x1p-27);
  CHECK_SAME(hs::tan(unknown(0x1.921fb54442d17p+0)), 0x1.9153d9443ed0bp+51);
  CHECK_SAME(hs::tan(unknown(0x1.921fb54442d18p+0)), 0x1.d02967c31cdb5p+53);
  CHECK_SAME(hs::tan(unknown(0x1.fffffffffffffp+9)), -0x1.48d5be43aea6bp-3);
  CHECK_SAME(hs::tan(unknown(0x1p+10)), -0x1.48d5be43ada02p-3);
  CHECK_SAME(hs::tan(unknown(0x1.fffffffffffffp+62)), -0x1.af0792001f856p+2);
  CHECK_SAME(hs::tan(unknown(0x1p+63)), 0x1.52f50e757941dp+6);
  CHECK_SAME(hs::tan(unknown(0x0.0000000000001p-1022)),
             0x0.0000000000001p-1022);
  CHECK_SAME(hs::tan(unknown(0x1p-1022)), 0x1p-1022);
  CHECK_SAME(hs::tan(unknown(0x1.fffffffffffffp+1023)), -0x1.4530cfe729484p-8);
  CHECK_SAME(hs::tan(unknown(-1.0)), -0x1.8eb245cbee3a6p+0);
  CHECK_SAME(hs::tan(unknown(0x1.921fb54442d18p+1)), -0x1.1a62633145c07p-53);
  CHECK_SAME(hs::tan(unknown(0x1.921fb54442d18p-1)), 0x1.fffffffffffffp-1);
}
CONSTEXPR_TEST(cmath, asin_at_its_limits) {
  CHECK_SAME(hs::asin(unknown(0x1.fffffffffffffp-28)), 0x1.fffffffffffffp-28);
  CHECK_SAME(hs::asin(unknown(0x1p-27)), 0x1p-27);
  CHECK_SAME(hs::asin(unknown(0x1.69fbe76c8b438p-1)), 0x1.920bea8c1e2eap-1);
  CHECK_SAME(hs::asin(unknown(0x1.69fbe76c8b439p-1)), 0x1.920bea8c1e2ecp-1);
  CHECK_SAME(hs::asin(unknown(0x1.ffdffffffffffp-1)), 0x1.8c77861fa862p+0);
  CHECK_SAME(hs::asin(unknown(0x1.ffep-1)), 0x1.8c77861fa8637p+0);
  CHECK_SAME(hs::asin(unknown(0x1.fffffffffffffp-1)), 0x1.921fb50442d18p+0);
  CHECK_SAME(hs::asin(unknown(1.0)), 0x1.921fb54442d18p+0);
  CHECK_SAME(hs::asin(unknown(0x0.0000000000001p-1022)),
             0x0.0000000000001p-1022);
  CHECK_SAME(hs::asin(unknown(0x1p-1022)), 0x1p-1022);
  CHECK_SAME(hs::asin(unknown(0x1.fffffffffffffp+1023)), not_a_number);
  CHECK_SAME(hs::asin(unknown(-0x1p-1)), -0x1.0c152382d7366p-1);
  CHECK_SAME(hs::asin(unknown(-1.0)), -0x1.921fb54442d18p+0);
  CHECK_SAME(hs::asin(unknown(0x1.8p+0)), not_a_number);
}
CONSTEXPR_TEST(cmath, acos_at_its_limits) {
  CHECK_SAME(hs::acos(unknown(0x1.fffffffffffffp-28)), 0x1.921fb52442d18p+0);
  CHECK_SAME(hs::acos(unknown(0x1p-27)), 0x1.921fb52442d18p+0);
  CHECK_SAME(hs::acos(unknown(0x1.69fbe76c8b438p-1)), 0x1.92337ffc67746p-1);
  CHECK_SAME(hs::acos(unknown(0x1.69fbe76c8b439p-1)), 0x1.92337ffc67745p-1);
  CHECK_SAME(hs::acos(unknown(0x1.ffdffffffffffp-1)), 0x1.6a0bc9269be0bp-6);
  CHECK_SAME(hs::acos(unknown(0x1.ffep-1)), 0x1.6a0bc9269b863p-6);
  CHECK_SAME(hs::acos(unknown(0x1.fffffffffffffp-1)), 0x1p-26);
  CHECK_SAME(hs::acos(unknown(1.0)), 0.0);
  CHECK_SAME(hs::acos(unknown(-0x1.ffe0000000001p-1)), 0x1.8f4b9db1f59b3p+1);
  CHECK_SAME(hs::acos(unknown(-0x1.ffep-1)), 0x1.8f4b9db1f59a8p+1);
  CHECK_SAME(hs::acos(unknown(-0x1.0000000000001p+0)), not_a_number);
  CHECK_SAME(hs::acos(unknown(-1.0)), 0x1.921fb54442d18p+1);
  CHECK_SAME(hs::acos(unknown(0x0.0000000000001p-1022)), 0x1.921fb54442d18p+0);
  CHECK_SAME(hs::acos(unknown(0x1p-1022)), 0x1.921fb54442d18p+0);
  CHECK_SAME(hs::acos(unknown(0x1.fffffffffffffp+1023)), not_a_number);
  CHECK_SAME(hs::acos(unknown(0.0)), 0x1.921fb54442d18p+0);
  CHECK_SAME(hs::acos(unknown(-0x1p-1)), 0x1.0c152382d7366p+1);
  CHECK_SAME(hs::acos(unknown(0x1p-1)), 0x1.0c152382d7366p+0);
  CHECK_SAME(hs::acos(unknown(-0x1.8p+0)), not_a_number);
}
CONSTEXPR_TEST(cmath, atan_at_its_limits) {
  CHECK_SAME(hs::atan(unknown(0x1.fffffffffffffp-28)), 0x1.fffffffffffffp-28);
  CHECK_SAME(hs::atan(unknown(0x1p-27)), 0x1p-27);
  CHECK_SAME(hs::atan(unknown(0x1.fffffffffffffp-1)), 0x1.921fb54442d18p-1);
  CHECK_SAME(hs::atan(unknown(1.0)), 0x1.921fb54442d18p-1);
  CHECK_SAME(hs::atan(unknown(0x1.fffffffffffffp+449)), 0x1.921fb54442d18p+0);
  CHECK_SAME(hs::atan(unknown(0x1p+450)), 0x1.921fb54442d18p+0);
  CHECK_SAME(hs::atan(unknown(0x1.fffffffffffffp+899)), 0x1.921fb54442d18p+0);
  CHECK_SAME(hs::atan(unknown(0x1p+900)), 0x1.921fb54442d18p+0);
  CHECK_SAME(hs::atan(unknown(0x0.0000000000001p-1022)),
             0x0.0000000000001p-1022);
  CHECK_SAME(hs::atan(unknown(0x1p-1022)), 0x1p-1022);
  CHECK_SAME(hs::atan(unknown(0x1.fffffffffffffp+1023)), 0x1.921fb54442d18p+0);
  CHECK_SAME(hs::atan(unknown(-1.0)), -0x1.921fb54442d18p-1);
  CHECK_SAME(hs::atan(unknown(-2.0)), -0x1.1b6e192ebbe44p+0);
  CHECK_SAME(hs::atan(unknown(0x1.1c37937e08p+53)), 0x1.921fb54442d18p+0);
}
CONSTEXPR_TEST(cmath, atan2_at_its_limits) {
  CHECK_SAME(hs::atan2(unknown(0.0), unknown(1.0)), 0.0);
  CHECK_SAME(hs::atan2(unknown(0.0), unknown(-1.0)), 0x1.921fb54442d18p+1);
  CHECK_SAME(hs::atan2(unknown(-0.0), unknown(-1.0)), -0x1.921fb54442d18p+1);
  CHECK_SAME(hs::atan2(unknown(1.0), unknown(0.0)), 0x1.921fb54442d18p+0);
  CHECK_SAME(hs::atan2(unknown(-1.0), unknown(0.0)), -0x1.921fb54442d18p+0);
  CHECK_SAME(hs::atan2(unknown(1.0), unknown(1.0)), 0x1.921fb54442d18p-1);
  CHECK_SAME(hs::atan2(unknown(1.0), unknown(-1.0)), 0x1.2d97c7f3321d2p+1);
  CHECK_SAME(hs::atan2(unknown(-1.0), unknown(-1.0)), -0x1.2d97c7f3321d2p+1);
  CHECK_SAME(hs::atan2(unknown(0x1p-900), unknown(0x1p-901)),
             0x1.1b6e192ebbe44p+0);
  CHECK_SAME(hs::atan2(unknown(0x1p-901), unknown(0x1p-900)),
             0x1.dac670561bb4fp-2);
  CHECK_SAME(hs::atan2(unknown(0x1p+900), unknown(0x1p+899)),
             0x1.1b6e192ebbe44p+0);
  CHECK_SAME(hs::atan2(unknown(1.0), unknown(0x1p+450)), 0x1p-450);
  CHECK_SAME(hs::atan2(unknown(1.0), unknown(0x1p+451)), 0x1p-451);
  CHECK_SAME(hs::atan2(unknown(0x1p-451), unknown(-1.0)), 0x1.921fb54442d18p+1);
  CHECK_SAME(hs::atan2(unknown(0x0.0000000000001p-1022), unknown(0x1p+1023)),
             0.0);
  CHECK_SAME(hs::atan2(unknown(0x1p+1023), unknown(0x0.0000000000001p-1022)),
             0x1.921fb54442d18p+0);
  CHECK_SAME(hs::atan2(unknown(0x0.0000000000001p-1022),
                       unknown(-0x0.0000000000001p-1022)),
             0x1.2d97c7f3321d2p+1);
  CHECK_SAME(hs::atan2(unknown(0x1p+60), unknown(1.0)), 0x1.921fb54442d18p+0);
  CHECK_SAME(hs::atan2(unknown(1.0), unknown(-0x1p+60)), 0x1.921fb54442d18p+1);
}
CONSTEXPR_TEST(cmath, tan_at_its_limits_for_float) {
  CHECK_SAME(hs::tan(unknown(0x1.fffffep-28F)), 0x1.fffffep-28F);
  CHECK_SAME(hs::tan(unknown(0x1p-27F)), 0x1p-27F);
  CHECK_SAME(hs::tan(unknown(0x1.921fb4p+0F)), 0x1.9437b4p+23F);
  CHECK_SAME(hs::tan(unknown(0x1.921fb6p+0F)), -0x1.5d1494p+24F);
  CHECK_SAME(hs::tan(unknown(0x1.fffffep+9F)), -0x1.48f692p-3F);
  CHECK_SAME(hs::tan(unknown(0x1p+10F)), -0x1.48d5bep-3F);
  CHECK_SAME(hs::tan(unknown(0x1.fffffep+62F)), -0x1.cb6cd4p-3F);
  CHECK_SAME(hs::tan(unknown(0x1p+63F)), 0x1.52f50ep+6F);
  CHECK_SAME(hs::tan(unknown(0x1p-149F)), 0x1p-149F);
  CHECK_SAME(hs::tan(unknown(0x1p-126F)), 0x1p-126F);
  CHECK_SAME(hs::tan(unknown(0x1.fffffep+127F)), -0x1.393d94p-1F);
  CHECK_SAME(hs::tan(unknown(-1.0F)), -0x1.8eb246p+0F);
}
CONSTEXPR_TEST(cmath, asin_at_its_limits_for_float) {
  CHECK_SAME(hs::asin(unknown(0x1.fffffep-28F)), 0x1.fffffep-28F);
  CHECK_SAME(hs::asin(unknown(0x1p-27F)), 0x1p-27F);
  CHECK_SAME(hs::asin(unknown(0x1.69fbe6p-1F)), 0x1.920be8p-1F);
  CHECK_SAME(hs::asin(unknown(0x1.69fbe8p-1F)), 0x1.920becp-1F);
  CHECK_SAME(hs::asin(unknown(0x1.ffdffep-1F)), 0x1.8c7758p+0F);
  CHECK_SAME(hs::asin(unknown(0x1.ffep-1F)), 0x1.8c7786p+0F);
  CHECK_SAME(hs::asin(unknown(0x1.fffffep-1F)), 0x1.920914p+0F);
  CHECK_SAME(hs::asin(unknown(1.0F)), 0x1.921fb6p+0F);
  CHECK_SAME(hs::asin(unknown(0x1p-149F)), 0x1p-149F);
  CHECK_SAME(hs::asin(unknown(0x1p-126F)), 0x1p-126F);
  CHECK_SAME(hs::asin(unknown(0x1.fffffep+127F)), float(not_a_number));
  CHECK_SAME(hs::asin(unknown(-0x1p-1F)), -0x1.0c1524p-1F);
  CHECK_SAME(hs::asin(unknown(-1.0F)), -0x1.921fb6p+0F);
  CHECK_SAME(hs::asin(unknown(0x1.8p+0F)), float(not_a_number));
}
CONSTEXPR_TEST(cmath, acos_at_its_limits_for_float) {
  CHECK_SAME(hs::acos(unknown(0x1.fffffep-28F)), 0x1.921fb6p+0F);
  CHECK_SAME(hs::acos(unknown(0x1p-27F)), 0x1.921fb6p+0F);
  CHECK_SAME(hs::acos(unknown(0x1.69fbe6p-1F)), 0x1.923382p-1F);
  CHECK_SAME(hs::acos(unknown(0x1.69fbe8p-1F)), 0x1.92338p-1F);
  CHECK_SAME(hs::acos(unknown(0x1.ffdffep-1F)), 0x1.6a171ap-6F);
  CHECK_SAME(hs::acos(unknown(0x1.ffep-1F)), 0x1.6a0bcap-6F);
  CHECK_SAME(hs::acos(unknown(0x1.fffffep-1F)), 0x1.6a09e6p-12F);
  CHECK_SAME(hs::acos(unknown(1.0F)), 0.0F);
  CHECK_SAME(hs::acos(unknown(-0x1.ffe002p-1F)), 0x1.8f4bb4p+1F);
  CHECK_SAME(hs::acos(unknown(-0x1.ffep-1F)), 0x1.8f4b9ep+1F);
  CHECK_SAME(hs::acos(unknown(-0x1.000002p+0F)), float(not_a_number));
  CHECK_SAME(hs::acos(unknown(-1.0F)), 0x1.921fb6p+1F);
  CHECK_SAME(hs::acos(unknown(0x1p-149F)), 0x1.921fb6p+0F);
  CHECK_SAME(hs::acos(unknown(0x1p-126F)), 0x1.921fb6p+0F);
  CHECK_SAME(hs::acos(unknown(0x1.fffffep+127F)), float(not_a_number));
  CHECK_SAME(hs::acos(unknown(0.0F)), 0x1.921fb6p+0F);
  CHECK_SAME(hs::acos(unknown(-0x1p-1F)), 0x1.0c1524p+1F);
  CHECK_SAME(hs::acos(unknown(0x1p-1F)), 0x1.0c1524p+0F);
  CHECK_SAME(hs::acos(unknown(-0x1.8p+0F)), float(not_a_number));
}
CONSTEXPR_TEST(cmath, atan_at_its_limits_for_float) {
  CHECK_SAME(hs::atan(unknown(0x1.fffffep-28F)), 0x1.fffffep-28F);
  CHECK_SAME(hs::atan(unknown(0x1p-27F)), 0x1p-27F);
  CHECK_SAME(hs::atan(unknown(0x1.fffffep-1F)), 0x1.921fb4p-1F);
  CHECK_SAME(hs::atan(unknown(1.0F)), 0x1.921fb6p-1F);
  CHECK_SAME(hs::atan(unknown(0x1p-149F)), 0x1p-149F);
  CHECK_SAME(hs::atan(unknown(0x1p-126F)), 0x1p-126F);
  CHECK_SAME(hs::atan(unknown(0x1.fffffep+127F)), 0x1.921fb6p+0F);
  CHECK_SAME(hs::atan(unknown(-1.0F)), -0x1.921fb6p-1F);
  CHECK_SAME(hs::atan(unknown(-2.0F)), -0x1.1b6e1ap+0F);
  CHECK_SAME(hs::atan(unknown(0x1.1c3794p+53F)), 0x1.921fb6p+0F);
}
CONSTEXPR_TEST(cmath, atan2_at_its_limits_for_float) {
  CHECK_SAME(hs::atan2(unknown(0.0F), unknown(1.0F)), 0.0F);
  CHECK_SAME(hs::atan2(unknown(0.0F), unknown(-1.0F)), 0x1.921fb6p+1F);
  CHECK_SAME(hs::atan2(unknown(-0.0F), unknown(-1.0F)), -0x1.921fb6p+1F);
  CHECK_SAME(hs::atan2(unknown(1.0F), unknown(0.0F)), 0x1.921fb6p+0F);
  CHECK_SAME(hs::atan2(unknown(-1.0F), unknown(0.0F)), -0x1.921fb6p+0F);
  CHECK_SAME(hs::atan2(unknown(1.0F), unknown(1.0F)), 0x1.921fb6p-1F);
  CHECK_SAME(hs::atan2(unknown(1.0F), unknown(-1.0F)), 0x1.2d97c8p+1F);
  CHECK_SAME(hs::atan2(unknown(-1.0F), unknown(-1.0F)), -0x1.2d97c8p+1F);
  CHECK_SAME(hs::atan2(unknown(0x1p+60F), unknown(1.0F)), 0x1.921fb6p+0F);
  CHECK_SAME(hs::atan2(unknown(1.0F), unknown(-0x1p+60F)), 0x1.921fb6p+1F);
}

// Numbers that quick ways once got wrong: the sign of large ones, and a divisor
// whose low part was too large.
CONSTEXPR_TEST(cmath, tan_of_large_numbers_has_the_right_sign) {
  CHECK_SAME(hs::tan(unknown(0x1.ffffffffffffdp+1023)), -0x1.ea5cc988e62dap-1);
  CHECK_SAME(hs::tan(unknown(-0x1.ffffffffffffdp+1023)), 0x1.ea5cc988e62dap-1);
  CHECK_SAME(hs::tan(unknown(0x1p+10F)), -0x1.48d5bep-3F);
}
CONSTEXPR_TEST(cmath, atan2_divides_exactly) {
  CHECK_SAME(
      hs::atan2(unknown(0x1.62e42fead449cp-1), unknown(0x1.0000000000002p+0)),
      0x1.36544daf896fdp-1);
  CHECK_SAME(
      hs::atan2(unknown(0x1.62e42fead449fp-1), unknown(0x1.921fb54442d17p+0)),
      0x1.a98b8bce98ee7p-2);
  CHECK_SAME(
      hs::atan2(unknown(0x1.6232bdd7abcd1p+9), unknown(0x1.0c7fffffffffep+10)),
      0x1.2a8a268b41ed6p-1);
  CHECK_SAME(
      hs::atan2(unknown(0x1.633ce8fb9f88p+9), unknown(0x1.0cbfffffffffdp+10)),
      0x1.2b02b69aa499cp-1);
}
// A slope just below half a step of the table. Seen from the first step, the
// rest needs one bit more than a double has.
CONSTEXPR_TEST(cmath, atan2_below_half_a_step) {
  const double up = unknown(0x1.ffffffffffffdp+0);
  CHECK_SAME(hs::atan2(up, unknown(0x1.fffffffffffffp+8)),
             0x1.ffff5555bbbb5p-9);
  CHECK_SAME(hs::atan2(up, unknown(0x1p+9)), 0x1.ffff5555bbbb4p-9);
  CHECK_SAME(hs::atan2(up, unknown(0x1.0000000000001p+9)),
             0x1.ffff5555bbbb2p-9);
  CHECK_SAME(hs::atan2(up, unknown(0x1.0000000000002p+9)), 0x1.ffff5555bbbbp-9);
  CHECK_SAME(hs::atan2(up, unknown(0x1.0000000000003p+9)),
             0x1.ffff5555bbbaep-9);
}
// The bits of a NaN are no row of the table of angles, which has 129 of them.
TEST(cmath, angles_of_a_nan_with_other_bits) {
  const double other = unknown(hs::bit_cast<double>(~0ULL));
  CHECK(hs::isnan(hs::atan2(other, 1.0)));
  CHECK(hs::isnan(hs::atan2(1.0, other)));
  CHECK(hs::isnan(hs::acos(other)));
}
namespace {
constexpr auto fast_angle_of = [](double up, double along) {
  return hs::detail::fast_atan2(up, along, false);
};
constexpr auto fast_angle_below_0 = [](double up, double along) {
  return hs::detail::fast_atan2(up, along, true);
};
} // namespace
TEST(cmath, quick_ways_of_tan_and_atan2_agree_with_the_exact_ones) {
  using namespace hs::detail;
  compare_ways(tan_formula(), tan_formula(), -27, 1050);
  for (int i = 0; i < 2; ++i) {
    const atan2_formula formula{i != 0};
    compare_ways(formula, formula, -40, 80, 1.7);
  }
  compare_ways<600>(fast_angle_of, atan2_formula{false}, -8, 16, 1.7);
  compare_ways(fast_angle_below_0, atan2_formula{true}, -8, 16, 1.7);
  // Each row of the table, on both sides of an eighth of a turn.
  for (int i = 0; i < 128; ++i) {
    const double x = (i + 0.3) / 128;
    const atan2_formula formula{false};
    CHECK(knows_its_error(formula, formula, x, 1.0));
    CHECK(knows_its_error(formula, formula, 1.0, x));
    CHECK(knows_its_error(fast_angle_of, formula, x, 1.0));
    CHECK(knows_its_error(fast_angle_of, formula, 1.0, x));
  }
}
TEST(cmath, quick_ways_of_asin_and_acos_agree_with_the_exact_ones) {
  using namespace hs::detail;
  const side_formula sine{true, false};
  const side_formula above{false, false};
  const side_formula below{false, true};
  compare_ways(sine, sine, -27, 27);
  compare_ways<500>([](double x) { return fast_asin(x, 0, false); }, sine, -7,
                    7);
  compare_ways(above, above, -27, 27);
  compare_ways(below, below, -27, 27);
  compare_ways([](double x) { return fast_asin(x, 1, true); }, above, -27, 27);
  compare_ways([](double x) { return fast_asin(x, 1, false); }, below, -27, 27);
}
// Each of them once claimed too little.
TEST(cmath, quick_ways_of_angles_know_their_errors) {
  using namespace hs::detail;
  const atan2_formula formula{false};
  const side_formula sine{true, false};
  CHECK(knows_its_error(sine, sine, 0x1.6f01855a2f7b6p-1));
  CHECK(knows_its_error(formula, formula, 0x1.fb006bfc7b254p-1, 1.0));
  CHECK(knows_its_error(formula, formula, 0x1.bedbe0ae9054p+52, 1.0));
  CHECK(knows_its_error(formula, formula, 0x1.c3688c192a4b6p+5,
                        0x1.e8ecf14e11d2p-48));
}

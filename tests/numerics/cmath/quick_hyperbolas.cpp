#include "quick_ways.hpp"

// The quick ways of asinh, acosh and atanh.

// Results that are so close to the middle between two numbers that the first
// quick way can't say which one is nearer, and then those that the second one
// has to leave to the exact way.
CONSTEXPR_TEST(cmath, asinh_near_the_middle) {
  CHECK_SAME(hs::asinh(unknown(0x1.49602fe7e0e48p+4)), 0x1.dbf2cb654a3dp+1);
  CHECK_SAME(hs::asinh(unknown(-0x1.6b03de32a1c85p+5)), -0x1.2087852279a4bp+2);
  CHECK_SAME(hs::asinh(unknown(0x1.4f392da2c466p+1)), 0x1.b0c5ca05d224ep+0);
  CHECK_SAME(hs::asinh(unknown(0x1.3f08c583cbp-5)), 0x1.3ef423ed38517p-5);
  CHECK_SAME(hs::asinh(unknown(-0x1.136caa3aa451ep+6)), -0x1.3b36c9b4baf5fp+2);
  CHECK_SAME(hs::asinh(unknown(0x1.0428f66a73554p+6)), 0x1.3790bb8cc0868p+2);
}
CONSTEXPR_TEST(cmath, acosh_near_the_middle) {
  CHECK_SAME(hs::acosh(unknown(0x1.233b090928bb5p+9)), 0x1.c3ddbde1003e6p+2);
  CHECK_SAME(hs::acosh(unknown(0x1.187ae94fb5571p+5)), 0x1.1000152fdba4ap+2);
  CHECK_SAME(hs::acosh(unknown(0x1.42a6bdef6978ep+8)), 0x1.9e0fd82833fdap+2);
  CHECK_SAME(hs::acosh(unknown(0x1.4c73194767c15p+8)), 0x1.9ff9fd8952215p+2);
}
CONSTEXPR_TEST(cmath, atanh_near_the_middle) {
  CHECK_SAME(hs::atanh(unknown(-0x1.020a7566eaap-9)), -0x1.020a8b3febe98p-9);
  CHECK_SAME(hs::atanh(unknown(-0x1.acafac20b68p-10)), -0x1.acafc52be4f05p-10);
  CHECK_SAME(hs::atanh(unknown(0x1.5367ca1585p-11)), 0x1.5367cd30f9508p-11);
}

// Where a way begins or ends, and the smallest and largest numbers.
CONSTEXPR_TEST(cmath, asinh_at_its_limits) {
  CHECK_SAME(hs::asinh(unknown(0x1.fffffffffffffp-28)), 0x1.fffffffffffffp-28);
  CHECK_SAME(hs::asinh(unknown(0x1p-27)), 0x1p-27);
  CHECK_SAME(hs::asinh(unknown(0x1.fffffffffffffp-8)), 0x1.fffeaaad110b5p-8);
  CHECK_SAME(hs::asinh(unknown(0x1p-7)), 0x1.fffeaaad110b6p-8);
  CHECK_SAME(hs::asinh(unknown(0x1.fffffffffffffp+499)), 0x1.5b4448e7fd9b1p+8);
  CHECK_SAME(hs::asinh(unknown(0x1p+500)), 0x1.5b4448e7fd9b1p+8);
  CHECK_SAME(hs::asinh(unknown(0x0.0000000000001p-1022)),
             0x0.0000000000001p-1022);
  CHECK_SAME(hs::asinh(unknown(0x1p-1022)), 0x1p-1022);
  CHECK_SAME(hs::asinh(unknown(0x1.fffffffffffffp+1023)), 0x1.633ce8fb9f87ep+9);
  CHECK_SAME(hs::asinh(unknown(-1.0)), -0x1.c34366179d427p-1);
  CHECK_SAME(hs::asinh(unknown(-100.0)), -0x1.53180a93d3c2ap+2);
}
CONSTEXPR_TEST(cmath, acosh_at_its_limits) {
  CHECK_SAME(hs::acosh(unknown(0x1.fffffffffffffp-1)), not_a_number);
  CHECK_SAME(hs::acosh(unknown(1.0)), 0.0);
  CHECK_SAME(hs::acosh(unknown(0x1.003ffffffffffp+0)), 0x1.6a025bf5108dap-5);
  CHECK_SAME(hs::acosh(unknown(0x1.004p+0)), 0x1.6a025bf510baep-5);
  CHECK_SAME(hs::acosh(unknown(0x1.fffffffffffffp+499)), 0x1.5b4448e7fd9b1p+8);
  CHECK_SAME(hs::acosh(unknown(0x1p+500)), 0x1.5b4448e7fd9b1p+8);
  CHECK_SAME(hs::acosh(unknown(0x0.0000000000001p-1022)), not_a_number);
  CHECK_SAME(hs::acosh(unknown(0x1p-1022)), not_a_number);
  CHECK_SAME(hs::acosh(unknown(0x1.fffffffffffffp+1023)), 0x1.633ce8fb9f87ep+9);
  CHECK_SAME(hs::acosh(unknown(0x1.8p+0)), 0x1.ecc2caec5160ap-1);
  CHECK_SAME(hs::acosh(unknown(100.0)), 0x1.531738dcbc627p+2);
}
CONSTEXPR_TEST(cmath, atanh_at_its_limits) {
  CHECK_SAME(hs::atanh(unknown(0x1.fffffffffffffp-28)), 0x1.fffffffffffffp-28);
  CHECK_SAME(hs::atanh(unknown(0x1p-27)), 0x1p-27);
  CHECK_SAME(hs::atanh(unknown(0x1.fffffffffffffp-8)), 0x1.000155588891ap-7);
  CHECK_SAME(hs::atanh(unknown(0x1p-7)), 0x1.000155588891bp-7);
  CHECK_SAME(hs::atanh(unknown(0x1.fffffffffffffp-2)), 0x1.193ea7aad030ap-1);
  CHECK_SAME(hs::atanh(unknown(0x1p-1)), 0x1.193ea7aad030bp-1);
  CHECK_SAME(hs::atanh(unknown(0x1.fffffffffffffp-1)), 0x1.2b708872320e2p+4);
  CHECK_SAME(hs::atanh(unknown(1.0)), inf);
  CHECK_SAME(hs::atanh(unknown(0x0.0000000000001p-1022)),
             0x0.0000000000001p-1022);
  CHECK_SAME(hs::atanh(unknown(0x1p-1022)), 0x1p-1022);
  CHECK_SAME(hs::atanh(unknown(0x1.fffffffffffffp+1023)), not_a_number);
  CHECK_SAME(hs::atanh(unknown(-0x1p-1)), -0x1.193ea7aad030bp-1);
  CHECK_SAME(hs::atanh(unknown(-1.0)), -inf);
  CHECK_SAME(hs::atanh(unknown(0x1.8p+0)), not_a_number);
}
CONSTEXPR_TEST(cmath, asinh_at_its_limits_for_float) {
  CHECK_SAME(hs::asinh(unknown(0x1.fffffep-28F)), 0x1.fffffep-28F);
  CHECK_SAME(hs::asinh(unknown(0x1p-27F)), 0x1p-27F);
  CHECK_SAME(hs::asinh(unknown(0x1.fffffep-8F)), 0x1.fffea8p-8F);
  CHECK_SAME(hs::asinh(unknown(0x1p-7F)), 0x1.fffeaap-8F);
  CHECK_SAME(hs::asinh(unknown(0x1p-149F)), 0x1p-149F);
  CHECK_SAME(hs::asinh(unknown(0x1p-126F)), 0x1p-126F);
  CHECK_SAME(hs::asinh(unknown(0x1.fffffep+127F)), 0x1.65a9f8p+6F);
  CHECK_SAME(hs::asinh(unknown(-1.0F)), -0x1.c34366p-1F);
  CHECK_SAME(hs::asinh(unknown(-100.0F)), -0x1.53180ap+2F);
}
CONSTEXPR_TEST(cmath, acosh_at_its_limits_for_float) {
  CHECK_SAME(hs::acosh(unknown(0x1.fffffep-1F)), float(not_a_number));
  CHECK_SAME(hs::acosh(unknown(1.0F)), 0.0F);
  CHECK_SAME(hs::acosh(unknown(0x1.003ffep+0F)), 0x1.69fcb4p-5F);
  CHECK_SAME(hs::acosh(unknown(0x1.004p+0F)), 0x1.6a025cp-5F);
  CHECK_SAME(hs::acosh(unknown(0x1p-149F)), float(not_a_number));
  CHECK_SAME(hs::acosh(unknown(0x1p-126F)), float(not_a_number));
  CHECK_SAME(hs::acosh(unknown(0x1.fffffep+127F)), 0x1.65a9f8p+6F);
  CHECK_SAME(hs::acosh(unknown(0x1.8p+0F)), 0x1.ecc2cap-1F);
  CHECK_SAME(hs::acosh(unknown(100.0F)), 0x1.531738p+2F);
}
CONSTEXPR_TEST(cmath, atanh_at_its_limits_for_float) {
  CHECK_SAME(hs::atanh(unknown(0x1.fffffep-28F)), 0x1.fffffep-28F);
  CHECK_SAME(hs::atanh(unknown(0x1p-27F)), 0x1p-27F);
  CHECK_SAME(hs::atanh(unknown(0x1.fffffep-8F)), 0x1.000154p-7F);
  CHECK_SAME(hs::atanh(unknown(0x1p-7F)), 0x1.000156p-7F);
  CHECK_SAME(hs::atanh(unknown(0x1.fffffep-2F)), 0x1.193ea6p-1F);
  CHECK_SAME(hs::atanh(unknown(0x1p-1F)), 0x1.193ea8p-1F);
  CHECK_SAME(hs::atanh(unknown(0x1.fffffep-1F)), 0x1.154246p+3F);
  CHECK_SAME(hs::atanh(unknown(1.0F)), float(inf));
  CHECK_SAME(hs::atanh(unknown(0x1p-149F)), 0x1p-149F);
  CHECK_SAME(hs::atanh(unknown(0x1p-126F)), 0x1p-126F);
  CHECK_SAME(hs::atanh(unknown(0x1.fffffep+127F)), float(not_a_number));
  CHECK_SAME(hs::atanh(unknown(-0x1p-1F)), -0x1.193ea8p-1F);
  CHECK_SAME(hs::atanh(unknown(-1.0F)), -float(inf));
  CHECK_SAME(hs::atanh(unknown(0x1.8p+0F)), float(not_a_number));
}

TEST(cmath, quick_ways_of_hyperbolas_agree_with_the_exact_ones) {
  using namespace hs::detail;
  compare_ways(asinh_formula(), asinh_formula(), -27, 400);
  compare_ways(WAY(fast_asinh<double>), asinh_formula(), -2, 500);
  compare_ways(acosh_formula(), acosh_formula(), 0, 400);
  compare_ways(WAY(fast_acosh<double>), acosh_formula(), 0, 500);
  compare_ways(atanh_formula(), atanh_formula(), -27, 27);
}
// Each of them once claimed too little.
TEST(cmath, quick_ways_of_hyperbolas_know_their_errors) {
  using namespace hs::detail;
  CHECK(
      knows_its_error(asinh_formula(), asinh_formula(), 0x1.ff0fc3f4f22b1p-8));
  CHECK(
      knows_its_error(acosh_formula(), acosh_formula(), 0x1.0001fe91a79c3p+0));
  CHECK(
      knows_its_error(acosh_formula(), acosh_formula(), 0x1.0000007f8e7e1p+0));
  CHECK(knows_its_error(WAY(fast_acosh<double>), acosh_formula(),
                        0x1.0000007f8e7e1p+0));
  CHECK(knows_its_error(atanh_formula(), atanh_formula(), 0x1.0192cad7afd1p-8));
}

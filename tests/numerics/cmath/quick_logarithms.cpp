#include "quick_ways.hpp"

// The quick ways of log2, log10 and log1p.

// Results that are so close to the middle between two numbers that the first
// quick way can't say which one is nearer, and then those that the second one
// has to leave to the exact way.
CONSTEXPR_TEST(cmath, log2_near_the_middle) {
  CHECK_SAME(hs::log2(unknown(0x1.706efc8d02a4p+4)), 0x1.219dde9e5edb1p+2);
  CHECK_SAME(hs::log2(unknown(0x1.6cfeff408ded1p+9)), 0x1.306026a081cefp+3);
  CHECK_SAME(hs::log2(unknown(0x1.5e0cad475789ep+9)), 0x1.2e71fe51afe05p+3);
  CHECK_SAME(hs::log2(unknown(0x1.eb7529730a156p+5)), 0x1.7c38167e7208dp+2);
  CHECK_SAME(hs::log2(unknown(0x1.50dea765c8b98p+9)), 0x1.2cac6ad6df9c7p+3);
  CHECK_SAME(hs::log2(unknown(0x1.332b01a6a19b9p+8)), 0x1.08698be4830a2p+3);
}
CONSTEXPR_TEST(cmath, log10_near_the_middle) {
  CHECK_SAME(hs::log10(unknown(0x1.6d1f1b972911ep+9)), 0x1.6e8619b54c73bp+1);
  CHECK_SAME(hs::log10(unknown(0x1.9f91996899b0cp+8)), 0x1.4f2fb09a6eec3p+1);
  CHECK_SAME(hs::log10(unknown(0x1.04697c9c4b23bp+3)), 0x1.d22e832765fd1p-1);
  CHECK_SAME(hs::log10(unknown(0x1.6cd1a97674a86p+9)), 0x1.6e7a4deea0f16p+1);
  CHECK_SAME(hs::log10(unknown(0x1.7bf16e58180b9p+6)), 0x1.fa47d4d1d9d9ep+0);
  CHECK_SAME(hs::log10(unknown(0x1.7f26ae83e5c37p+8)), 0x1.4aabdee572b77p+1);
}
CONSTEXPR_TEST(cmath, log1p_near_the_middle) {
  CHECK_SAME(hs::log1p(unknown(0x1.c309cdcbe16d9p+8)), 0x1.8747f4f9d7be7p+2);
  CHECK_SAME(hs::log1p(unknown(0x1.757b9098f3dbdp+8)), 0x1.7b3c235cea005p+2);
  CHECK_SAME(hs::log1p(unknown(0x1.38f956246ab3dp+9)), 0x1.9c371b945515ap+2);
  CHECK_SAME(hs::log1p(unknown(0x1.333e28e9827e5p+9)), 0x1.9b08ca9cf5b45p+2);
  CHECK_SAME(hs::log1p(unknown(0x1.0aa07cdbb2302p+9)), 0x1.91f9ca78268d4p+2);
}

// Where a way begins or ends, and the smallest and largest numbers.
CONSTEXPR_TEST(cmath, log2_at_its_limits) {
  CHECK_SAME(hs::log2(unknown(0x1.fbfffffffffffp-1)), -0x1.72c7ba20f7384p-7);
  CHECK_SAME(hs::log2(unknown(0x1.fcp-1)), -0x1.72c7ba20f7327p-7);
  CHECK_SAME(hs::log2(unknown(0x1.fffffffffffffp-1)), -0x1.71547652b82fep-53);
  CHECK_SAME(hs::log2(unknown(1.0)), 0.0);
  CHECK_SAME(hs::log2(unknown(0x1.01fffffffffffp+0)), 0x1.6fe50b6ef079ap-7);
  CHECK_SAME(hs::log2(unknown(0x1.02p+0)), 0x1.6fe50b6ef0851p-7);
  CHECK_SAME(hs::log2(unknown(0x0.0000000000001p-1022)), -0x1.0c8p+10);
  CHECK_SAME(hs::log2(unknown(0x1p-1022)), -0x1.ffp+9);
  CHECK_SAME(hs::log2(unknown(0x1.fffffffffffffp+1023)), 0x1p+10);
  CHECK_SAME(hs::log2(unknown(0x1p-3)), -3.0);
  CHECK_SAME(hs::log2(unknown(0x1p+10)), 10.0);
  CHECK_SAME(hs::log2(unknown(3.0)), 0x1.95c01a39fbd68p+0);
}
CONSTEXPR_TEST(cmath, log10_at_its_limits) {
  CHECK_SAME(hs::log10(unknown(0x1.fbfffffffffffp-1)), -0x1.be76bd77b5033p-9);
  CHECK_SAME(hs::log10(unknown(0x1.fcp-1)), -0x1.be76bd77b4fc3p-9);
  CHECK_SAME(hs::log10(unknown(0x1.fffffffffffffp-1)), -0x1.bcb7b1526e50fp-55);
  CHECK_SAME(hs::log10(unknown(1.0)), 0.0);
  CHECK_SAME(hs::log10(unknown(0x1.01fffffffffffp+0)), 0x1.bafd47221ec4ap-9);
  CHECK_SAME(hs::log10(unknown(0x1.02p+0)), 0x1.bafd47221ed26p-9);
  CHECK_SAME(hs::log10(unknown(0x0.0000000000001p-1022)),
             -0x1.434e6420f4374p+8);
  CHECK_SAME(hs::log10(unknown(0x1p-1022)), -0x1.33a7146f72a42p+8);
  CHECK_SAME(hs::log10(unknown(0x1.fffffffffffffp+1023)), 0x1.34413509f79ffp+8);
  CHECK_SAME(hs::log10(unknown(0x1.0624dd2f1a9fcp-10)), -3.0);
  CHECK_SAME(hs::log10(unknown(0x1.0f0cf064dd592p+73)), 22.0);
  CHECK_SAME(hs::log10(unknown(0x1.f4p+9)), 3.0);
}
CONSTEXPR_TEST(cmath, log1p_at_its_limits) {
  CHECK_SAME(hs::log1p(unknown(0x1.fffffffffffffp-56)), 0x1.fffffffffffffp-56);
  CHECK_SAME(hs::log1p(unknown(0x1p-55)), 0x1p-55);
  CHECK_SAME(hs::log1p(unknown(-0x1.0000000000001p-55)),
             -0x1.0000000000001p-55);
  CHECK_SAME(hs::log1p(unknown(-0x1p-55)), -0x1p-55);
  CHECK_SAME(hs::log1p(unknown(0x1.fffffffffffffp-8)), 0x1.fe02a6b106788p-8);
  CHECK_SAME(hs::log1p(unknown(0x1p-7)), 0x1.fe02a6b106789p-8);
  CHECK_SAME(hs::log1p(unknown(-0x1.0000000000001p-7)), -0x1.010157588de72p-7);
  CHECK_SAME(hs::log1p(unknown(-0x1p-7)), -0x1.010157588de71p-7);
  CHECK_SAME(hs::log1p(unknown(-0x1.0000000000001p+0)), not_a_number);
  CHECK_SAME(hs::log1p(unknown(-1.0)), -inf);
  CHECK_SAME(hs::log1p(unknown(0x1.fffffffffffffp+52)), 0x1.25e4f7b2737fap+5);
  CHECK_SAME(hs::log1p(unknown(0x1p+53)), 0x1.25e4f7b2737fap+5);
  CHECK_SAME(hs::log1p(unknown(0x1.fffffffffffffp+976)), 0x1.529a36bc63dc6p+9);
  CHECK_SAME(hs::log1p(unknown(0x1p+977)), 0x1.529a36bc63dc6p+9);
  CHECK_SAME(hs::log1p(unknown(0x0.0000000000001p-1022)),
             0x0.0000000000001p-1022);
  CHECK_SAME(hs::log1p(unknown(0x1p-1022)), 0x1p-1022);
  CHECK_SAME(hs::log1p(unknown(0x1.fffffffffffffp+1023)), 0x1.62e42fefa39efp+9);
  CHECK_SAME(hs::log1p(unknown(1.0)), 0x1.62e42fefa39efp-1);
  CHECK_SAME(hs::log1p(unknown(-0x1p-1)), -0x1.62e42fefa39efp-1);
}
CONSTEXPR_TEST(cmath, log2_at_its_limits_for_float) {
  CHECK_SAME(hs::log2(unknown(0x1.fbfffep-1F)), -0x1.72c874p-7F);
  CHECK_SAME(hs::log2(unknown(0x1.fcp-1F)), -0x1.72c7bap-7F);
  CHECK_SAME(hs::log2(unknown(0x1.fffffep-1F)), -0x1.715478p-24F);
  CHECK_SAME(hs::log2(unknown(1.0F)), 0.0F);
  CHECK_SAME(hs::log2(unknown(0x1.01fffep+0F)), 0x1.6fe39cp-7F);
  CHECK_SAME(hs::log2(unknown(0x1.02p+0F)), 0x1.6fe50cp-7F);
  CHECK_SAME(hs::log2(unknown(0x1p-149F)), -149.0F);
  CHECK_SAME(hs::log2(unknown(0x1p-126F)), -126.0F);
  CHECK_SAME(hs::log2(unknown(0x1.fffffep+127F)), 128.0F);
  CHECK_SAME(hs::log2(unknown(0x1p-3F)), -3.0F);
  CHECK_SAME(hs::log2(unknown(3.0F)), 0x1.95c01ap+0F);
}
CONSTEXPR_TEST(cmath, log10_at_its_limits_for_float) {
  CHECK_SAME(hs::log10(unknown(0x1.fbfffep-1F)), -0x1.be779ep-9F);
  CHECK_SAME(hs::log10(unknown(0x1.fcp-1F)), -0x1.be76bep-9F);
  CHECK_SAME(hs::log10(unknown(0x1.fffffep-1F)), -0x1.bcb7b2p-26F);
  CHECK_SAME(hs::log10(unknown(1.0F)), 0.0F);
  CHECK_SAME(hs::log10(unknown(0x1.01fffep+0F)), 0x1.bafb8ep-9F);
  CHECK_SAME(hs::log10(unknown(0x1.02p+0F)), 0x1.bafd48p-9F);
  CHECK_SAME(hs::log10(unknown(0x1p-149F)), -0x1.66d3e8p+5F);
  CHECK_SAME(hs::log10(unknown(0x1p-126F)), -0x1.2f703p+5F);
  CHECK_SAME(hs::log10(unknown(0x1.fffffep+127F)), 0x1.344136p+5F);
  CHECK_SAME(hs::log10(unknown(0x1.0624dep-10F)), -3.0F);
  CHECK_SAME(hs::log10(unknown(0x1.f4p+9F)), 3.0F);
}
CONSTEXPR_TEST(cmath, log1p_at_its_limits_for_float) {
  CHECK_SAME(hs::log1p(unknown(0x1.fffffep-56F)), 0x1.fffffep-56F);
  CHECK_SAME(hs::log1p(unknown(0x1p-55F)), 0x1p-55F);
  CHECK_SAME(hs::log1p(unknown(-0x1.000002p-55F)), -0x1.000002p-55F);
  CHECK_SAME(hs::log1p(unknown(-0x1p-55F)), -0x1p-55F);
  CHECK_SAME(hs::log1p(unknown(0x1.fffffep-8F)), 0x1.fe02a4p-8F);
  CHECK_SAME(hs::log1p(unknown(0x1p-7F)), 0x1.fe02a6p-8F);
  CHECK_SAME(hs::log1p(unknown(-0x1.000002p-7F)), -0x1.01015ap-7F);
  CHECK_SAME(hs::log1p(unknown(-0x1p-7F)), -0x1.010158p-7F);
  CHECK_SAME(hs::log1p(unknown(-0x1.000002p+0F)), float(not_a_number));
  CHECK_SAME(hs::log1p(unknown(-1.0F)), -float(inf));
  CHECK_SAME(hs::log1p(unknown(0x1.fffffep+52F)), 0x1.25e4f8p+5F);
  CHECK_SAME(hs::log1p(unknown(0x1p+53F)), 0x1.25e4f8p+5F);
  CHECK_SAME(hs::log1p(unknown(0x1p-149F)), 0x1p-149F);
  CHECK_SAME(hs::log1p(unknown(0x1p-126F)), 0x1p-126F);
  CHECK_SAME(hs::log1p(unknown(0x1.fffffep+127F)), 0x1.62e43p+6F);
  CHECK_SAME(hs::log1p(unknown(1.0F)), 0x1.62e43p-1F);
  CHECK_SAME(hs::log1p(unknown(-0x1p-1F)), -0x1.62e43p-1F);
}

// 1 + x has an inverse here that isn't a normal number.
CONSTEXPR_TEST(cmath, log1p_of_the_largest_numbers) {
  CHECK_SAME(hs::log1p(unknown(0x1.ffffffffffffcp+1023)), 0x1.62e42fefa39efp+9);
  CHECK_SAME(hs::log1p(unknown(0x1.ffffffffffffdp+1023)), 0x1.62e42fefa39efp+9);
  CHECK_SAME(hs::log1p(unknown(0x1.ffffffffffffep+1023)), 0x1.62e42fefa39efp+9);
}
namespace {
constexpr auto fast_log1p = [](const auto &x) {
  return hs::detail::fast_logarithm(hs::detail::add_exactly<double>(1, x.high));
};
} // namespace
TEST(cmath, quick_ways_of_logarithms_agree_with_the_exact_ones) {
  using namespace hs::detail;
  const auto minus = [](const auto &x) { return log1p_formula()(-x); };
  const auto fast_minus = [](const auto &x) { return fast_log1p(-x); };
  compare_ways(log_formula<2>(), log_formula<2>(), -1022, 2046);
  compare_ways(WAY(fast_log<2, double>), log_formula<2>(), -1022, 2046);
  compare_ways(log_formula<10>(), log_formula<10>(), -1022, 2046);
  compare_ways(WAY(fast_log<10, double>), log_formula<10>(), -1022, 2046);
  compare_ways(log1p_formula(), log1p_formula(), -50, 1020);
  compare_ways(fast_log1p, log1p_formula(), -2, 970);
  compare_ways(minus, minus, -50, 50);
  compare_ways(fast_minus, minus, -2, 2);
}
// It once claimed too little.
TEST(cmath, log1p_knows_its_error) {
  using hs::detail::log1p_formula;
  CHECK(
      knows_its_error(log1p_formula(), log1p_formula(), 0x1.4b095854b22cp+72));
  CHECK(knows_its_error(fast_log1p, log1p_formula(), 0x1.4b095854b22cp+72));
}

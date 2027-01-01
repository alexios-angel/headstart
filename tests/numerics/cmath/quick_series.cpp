#include "quick_ways.hpp"

// sin, tan, asin, atan and atanh of a number below 1 / 8 have a short series.

// It can't say which number is nearer here.
CONSTEXPR_TEST(cmath, small_numbers_near_the_middle) {
  CHECK_SAME(hs::sin(unknown(-0x1.f6ea478fb383dp-4)), -0x1.f5a70a058280dp-4);
  CHECK_SAME(hs::sin(unknown(0x1.7a1af1b188507p-4)), 0x1.79918871dd645p-4);
  CHECK_SAME(hs::sin(unknown(-0x1.f51c10e26429ap-4)), -0x1.f3dc4af2626c9p-4);
  CHECK_SAME(hs::tan(unknown(-0x1.711455bd7bcf6p-4)), -0x1.7214e26972dfcp-4);
  CHECK_SAME(hs::tan(unknown(-0x1.6cdc813c61544p-4)), -0x1.6dd4570e2a024p-4);
  CHECK_SAME(hs::tan(unknown(-0x1.e2760f48d43aap-4)), -0x1.e4b471cd5792fp-4);
  CHECK_SAME(hs::asin(unknown(0x1.f5aa6fd6d7abbp-4)), 0x1.f6edb3fa227b7p-4);
  CHECK_SAME(hs::asin(unknown(-0x1.c00ccb988d16p-4)), -0x1.c0f2c76dc6a0dp-4);
  CHECK_SAME(hs::asin(unknown(-0x1.d92d260fbcc62p-4)), -0x1.da3c346567ed4p-4);
  CHECK_SAME(hs::atan(unknown(0x1.25f5edb29419ap-4)), 0x1.25752009eaf4cp-4);
  CHECK_SAME(hs::atan(unknown(-0x1.9016c5d0669fap-4)), -0x1.8ed2e3025d8bfp-4);
  CHECK_SAME(hs::atan(unknown(0x1.b3c3e13fcc6fep-4)), 0x1.b221d64b3cbe1p-4);
  CHECK_SAME(hs::atanh(unknown(0x1.7011fc2e813cap-4)), 0x1.7110d86ba3972p-4);
  CHECK_SAME(hs::atanh(unknown(0x1.e0484c5a1087ap-4)), 0x1.e2807c819d14cp-4);
  CHECK_SAME(hs::atanh(unknown(-0x1.b9c829255228p-4)), -0x1.bb81cd053c6bfp-4);
}
CONSTEXPR_TEST(cmath, small_numbers_at_their_limits) {
  CHECK_SAME(hs::sin(unknown(0x1p-3)), 0x1.feaaeee86ee36p-4);
  CHECK_SAME(hs::sin(unknown(0x1.fffffffffffffp-4)), 0x1.feaaeee86ee35p-4);
  CHECK_SAME(hs::sin(unknown(-0.0)), -0.0);
  CHECK_SAME(hs::sin(unknown(0x1p-3F)), 0x1.feaaeep-4F);
  CHECK_SAME(hs::sin(unknown(0x1.fffffep-4F)), 0x1.feaaecp-4F);
  CHECK_SAME(hs::sin(unknown(-0.0F)), -0.0F);
  CHECK_SAME(hs::tan(unknown(0x1p-3)), 0x1.01577af1511a5p-3);
  CHECK_SAME(hs::tan(unknown(0x1.fffffffffffffp-4)), 0x1.01577af1511a4p-3);
  CHECK_SAME(hs::tan(unknown(-0.0)), -0.0);
  CHECK_SAME(hs::tan(unknown(0x1p-3F)), 0x1.01577ap-3F);
  CHECK_SAME(hs::tan(unknown(0x1.fffffep-4F)), 0x1.01577ap-3F);
  CHECK_SAME(hs::tan(unknown(-0.0F)), -0.0F);
  CHECK_SAME(hs::asin(unknown(0x1p-3)), 0x1.00abe0c129e1ep-3);
  CHECK_SAME(hs::asin(unknown(0x1.fffffffffffffp-4)), 0x1.00abe0c129e1ep-3);
  CHECK_SAME(hs::asin(unknown(-0.0)), -0.0);
  CHECK_SAME(hs::asin(unknown(0x1p-3F)), 0x1.00abep-3F);
  CHECK_SAME(hs::asin(unknown(0x1.fffffep-4F)), 0x1.00abep-3F);
  CHECK_SAME(hs::asin(unknown(-0.0F)), -0.0F);
  CHECK_SAME(hs::atan(unknown(0x1p-3)), 0x1.fd5ba9aac2f6ep-4);
  CHECK_SAME(hs::atan(unknown(0x1.fffffffffffffp-4)), 0x1.fd5ba9aac2f6dp-4);
  CHECK_SAME(hs::atan(unknown(-0.0)), -0.0);
  CHECK_SAME(hs::atan(unknown(0x1p-3F)), 0x1.fd5baap-4F);
  CHECK_SAME(hs::atan(unknown(0x1.fffffep-4F)), 0x1.fd5ba8p-4F);
  CHECK_SAME(hs::atan(unknown(-0.0F)), -0.0F);
  CHECK_SAME(hs::atanh(unknown(0x1p-3)), 0x1.015891c9eaef7p-3);
  CHECK_SAME(hs::atanh(unknown(0x1.fffffffffffffp-4)), 0x1.015891c9eaef7p-3);
  CHECK_SAME(hs::atanh(unknown(-0.0)), -0.0);
  CHECK_SAME(hs::atanh(unknown(0x1p-3F)), 0x1.015892p-3F);
  CHECK_SAME(hs::atanh(unknown(0x1.fffffep-4F)), 0x1.01589p-3F);
  CHECK_SAME(hs::atanh(unknown(-0.0F)), -0.0F);
}

TEST(cmath, series_for_small_numbers_know_their_errors) {
  using namespace hs::detail;
  const auto series = [](small_function f) {
    return [f](double x) { return find_small(f, x); };
  };
  compare_ways<990>(series(small_sin), sine_formula<0>(), -30, 27);
  compare_ways<990>(series(small_tan), tan_formula(), -30, 27);
  compare_ways<990>(series(small_asin), side_formula{true, false}, -30, 27);
  compare_ways<990>(
      series(small_atan),
      [](const auto &x) { return atan2_formula{false}(x, wide_one<4>); }, -30,
      27);
  compare_ways<990>(series(small_atanh), atanh_formula(), -30, 27);
}

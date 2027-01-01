#include "quick_ways.hpp"

// The quick ways of exp, log, sin, cos and pow.

// The exact results lie less than 1/1000 of a unit beside the middle between
// two numbers. A quick way that trusts itself too much takes the wrong one.
CONSTEXPR_TEST(cmath, exp_near_the_middle) {
  CHECK_SAME(hs::exp(0x1.816d804b8b3c1p+7), 0x1.04e5f72f65484p+278);
  CHECK_SAME(hs::exp(0x1.b268889d392c5p+6), 0x1.9a0f170ca08d0p+156);
  CHECK_SAME(hs::exp(0x1.fe9b8b95c0d3dp+6), 0x1.1e92e096eab8ep+184);
}
CONSTEXPR_TEST(cmath, log_near_the_middle) {
  CHECK_SAME(hs::log(0x1.ffffffffffffep-1), -0x1.0000000000001p-52);
  CHECK_SAME(hs::log(0x1.ffffffffffcap-1), -0x1.b00000000016dp-44);
  CHECK_SAME(hs::log(0x1.fffffffffff5p-1), -0x1.600000000003dp-46);
}
CONSTEXPR_TEST(cmath, sin_near_the_middle) {
  CHECK_SAME(hs::sin(-0x1.46defccac7acep+6), -0x1.29bb5062e265dp-5);
  CHECK_SAME(hs::sin(0x1.3e4ff8147e9b7p-7), 0x1.3e4eaffe8bea6p-7);
  CHECK_SAME(hs::sin(0x1.a86818c0b4dbcp+416), 0x1.533504f733f23p-6);
}
CONSTEXPR_TEST(cmath, cos_near_the_middle) {
  CHECK_SAME(hs::cos(-0x1.50703f8377116p+5), -0x1.658e888f1cac4p-2);
  CHECK_SAME(hs::cos(0x1.535b6a6471c74p+47), -0x1.ffe5706a33201p-1);
  CHECK_SAME(hs::cos(0x1.062b6a26d3ec2p+16), -0x1.baba9b1974b0cp-38);
}
// 99^8 and 17^13 lie exactly in the middle.
CONSTEXPR_TEST(cmath, pow_near_the_middle) {
  CHECK_SAME(hs::pow(99.0, 8.0), 0x1.0642834a61550p+53);
  CHECK_SAME(hs::pow(17.0, 13.0), 0x1.19814a3a69768p+53);
  CHECK_SAME(hs::pow(0x1.ffffefbfdad54p-1, -0x1.5fc17ca77fb59p+28),
             0x1.a350fedc08b51p+257);
}

// The way with doubles gets each of these wrong if it takes half of its error
// for all there is.
CONSTEXPR_TEST(cmath, exp_and_log_need_all_of_the_error) {
  CHECK_SAME(hs::exp(unknown(0x1.08341443f640bp+6)), 0x1.394430c300fc3p+95);
  CHECK_SAME(hs::exp(unknown(0x1.11488e09f4919p+5)), 0x1.377f79ce4b18fp+49);
  CHECK_SAME(hs::exp(unknown(0x1.ff6aad855b454p-2)), 0x1.a5d5112aad2c9p+0);
  CHECK_SAME(hs::exp(unknown(0x1.3288ed0a9144cp+8)), 0x1.2d91070452febp+442);
  CHECK_SAME(hs::exp(unknown(0x1.9ff4d69f382dp+7)), 0x1.08dda3d7f32b3p+300);
  CHECK_SAME(hs::log(unknown(0x1.05a0deffc259ap+0)), 0x1.6450a4622681bp-6);
  CHECK_SAME(hs::log(unknown(0x1.4c6b066013804p+5)), 0x1.dd0cc245e8849p+1);
  CHECK_SAME(hs::log(unknown(0x1.ffffffc8687f2p-1)), -0x1.bcbc071824e61p-28);
}
// The double that is nearest to each of these results is the middle between two
// floats, and rounding that once more gives the wrong one. Of all floats only
// these five have such a logarithm, and none such an exp, sin or cos.
CONSTEXPR_TEST(cmath, floats_are_rounded_only_once) {
  CHECK_SAME(hs::log(unknown(0x1.827a74p-7F)), -0x1.1c2b1ep+2F);
  CHECK_SAME(hs::log(unknown(0x1.2f1fd6p+3F)), 0x1.1fcbcep+1F);
  CHECK_SAME(hs::log(unknown(0x1.bacb4ap+25F)), 0x1.1e0696p+4F);
  CHECK_SAME(hs::log(unknown(0x1.b121a6p+76F)), 0x1.a9a3f2p+5F);
  CHECK_SAME(hs::log(unknown(0x1.6351d8p+95F)), 0x1.08b512p+6F);
  CHECK_SAME(hs::pow(unknown(0x1.8436cap-6F), -0x1.5d6854p-2F), 0x1.cafeeap+1F);
  CHECK_SAME(hs::pow(unknown(0x1.0c539ap+3F), 0x1.f5d31ap+1F), 0x1.04ed72p+12F);
}
// What is known of the first two leaves it open on which side of 1 + 1 / 2^24
// they are, which is the middle between two floats.
TEST(cmath, quick_ways_do_not_guess_a_float) {
  using number = hs::detail::quick_number<double>;
  float result = 0;
  CHECK(!hs::detail::round_quickly(number{0x1.0000010004p+0, 0, 0x1.8p-38},
                                   result));
  CHECK(!hs::detail::round_quickly(number{0x1.000000fffcp+0, 0, 0x1.8p-38},
                                   result));
  CHECK(
      hs::detail::round_quickly(number{0x1.00000101p+0, 0, 0x1.8p-38}, result));
  CHECK_SAME(result, 0x1.000002p+0F);
}
CONSTEXPR_TEST(cmath, sin_needs_all_of_the_error) {
  CHECK_SAME(hs::sin(unknown(0x1.144a54a23af48p+5)), 0x1.5bb9367ab22afp-6);
  CHECK_SAME(hs::sin(unknown(0x1.3054e8fb89c17p+6)), 0x1.43cee36dc8243p-1);
  CHECK_SAME(hs::sin(unknown(0x1.a21abe3758488p-4)), 0x1.a160f6c0e3481p-4);
  CHECK_SAME(hs::sin(unknown(0x1.d8bc4b5e2f9a6p+5)), 0x1.2062f39660e31p-1);
}
CONSTEXPR_TEST(cmath, cos_needs_all_of_the_error) {
  CHECK_SAME(hs::cos(unknown(0x1.1da63ac78640ap+2)), -0x1.f8eee579d07cbp-3);
  CHECK_SAME(hs::cos(unknown(0x1.6c8a73ee17ff6p+3)), 0x1.8b4c12d3595a3p-2);
  CHECK_SAME(hs::cos(unknown(0x1.0c53d3d1f51b4p+6)), -0x1.c8c8e55eabccfp-2);
  CHECK_SAME(hs::cos(unknown(0x1.3fd04328bd3fcp+0)), 0x1.43990d79e5fd3p-2);
  CHECK_SAME(hs::cos(unknown(0x1.dec6966432c82p-1)), 0x1.2ffd7d1d6db49p-1);
  CHECK_SAME(hs::cos(unknown(0x1.bf29121b919a8p+0)), -0x1.666fde9583a59p-3);
}
CONSTEXPR_TEST(cmath, pow_needs_all_of_the_error) {
  CHECK_SAME(
      hs::pow(unknown(0x1.0d8c579bf405ep+6), unknown(-0x1.3d046aa279fp+1)),
      0x1.f0774dc115249p-16);
  CHECK_SAME(
      hs::pow(unknown(0x1.88d3675bcd9aap+4), unknown(0x1.d10e23c0a3268p+0)),
      0x1.4f2884a528cd3p+8);
  CHECK_SAME(
      hs::pow(unknown(0x1.007f5c1058e08p+0), unknown(0x1.2dd3c917ec6a3p+15)),
      0x1.2868ab04a503p+108);
  CHECK_SAME(
      hs::pow(unknown(0x1.0000006fbe946p+0), unknown(-0x1.bb951f6f95acbp+21)),
      0x1.d1cfc8f658a16p-1);
}
// Here the logarithm has to be exact to its last part.
CONSTEXPR_TEST(cmath, large_powers_of_numbers_near_1) {
  CHECK_SAME(
      hs::pow(unknown(0x1.0039c73155dp+0), unknown(-0x1.fe18b3e43ddecp+13)),
      0x1.2fed29d34fdp-21);
  CHECK_SAME(
      hs::pow(unknown(0x1.0000005b8b31ep+0), unknown(-0x1.a685b434983a3p+30)),
      0x1.6b6ae6e999a17p-55);
}

// Where the quick ways change how they go on, and what isn't a normal number.
CONSTEXPR_TEST(cmath, exp_at_its_limits) {
  CHECK_SAME(hs::exp(0x1p-55), 1.0);
  CHECK_SAME(hs::exp(-0x1p-54), 1.0);
  CHECK_SAME(hs::exp(0x1p-53), 0x1.0000000000001p0);
  CHECK_SAME(hs::exp(0x1.62e42fefa39efp+9), 0x1.fffffffffff2ap+1023);
  CHECK_SAME(hs::exp(0x1.62e42fefa39f0p+9), inf);
  CHECK_SAME(hs::exp(1024.0), inf);
  CHECK_SAME(hs::exp(-1024.0), 0.0);
}
CONSTEXPR_TEST(cmath, exp_below_the_normal_numbers) {
  CHECK_SAME(hs::exp(-0x1.6232bdd7abcd2p+9), 0x1.000000000007cp-1022);
  CHECK_SAME(hs::exp(-0x1.6232bdd7abcd3p+9), 0x0.ffffffffffe7cp-1022);
  CHECK_SAME(hs::exp(-0x1.68p+9), 0x0.0000993b4dc95p-1022);
  CHECK_SAME(hs::exp(-0x1.74910d52d3051p+9), 0x1p-1074);
  CHECK_SAME(hs::exp(-0x1.74910d52d3052p+9), 0.0);
  CHECK_SAME(hs::exp(-100.0F), 0x1.bp-145F);
}
CONSTEXPR_TEST(cmath, log_at_its_limits) {
  CHECK_SAME(hs::log(0x1p-1074), -0x1.74385446d71c3p+9);
  CHECK_SAME(hs::log(0x1p-1023), -0x1.628b76e3a7b61p+9);
  CHECK_SAME(hs::log(0x1p-1022), -0x1.6232bdd7abcd2p+9);
  CHECK_SAME(hs::log(0x1.fffffffffffffp+1023), 0x1.62e42fefa39efp+9);
  CHECK_SAME(hs::log(0x1.0000000000001p0), 0x1.fffffffffffffp-53);
  CHECK_SAME(hs::log(0x1.ff7fffffffffep-1), -0x1.0020055655c8ap-10);
  CHECK_SAME(hs::log(0x1.ff8p-1), -0x1.0020055655889p-10);
  CHECK_SAME(hs::log(0x1.007ffffffffffp0), 0x1.ff802a9ab0ce8p-10);
  CHECK_SAME(hs::log(0x1.008p0), 0x1.ff802a9ab10e6p-10);
}
CONSTEXPR_TEST(cmath, sin_at_its_limits) {
  CHECK_SAME(hs::sin(0x1.fffffffffffffp-31), 0x1.fffffffffffffp-31);
  CHECK_SAME(hs::sin(0x1p-26), 0x1p-26);
  CHECK_SAME(hs::sin(0x1.fffffffffffffp-8), 0x1.fffeaaaaeeeeep-8);
  CHECK_SAME(hs::sin(-0x1p-7), -0x1.fffeaaaaeeeefp-8);
  CHECK_SAME(hs::sin(half_pi), 1.0);
  CHECK_SAME(hs::sin(2 * half_pi), 0x1.1a62633145c07p-53);
  CHECK_SAME(hs::sin(0x1p62), -0x1.67e57355f0147p-1);
  CHECK_SAME(hs::sin(0x1p63), 0x1.fff6dfd42dc54p-1);
  CHECK_SAME(hs::sin(0x1.fffffffffffffp+1023), 0x1.452fc98b34e97p-8);
}
CONSTEXPR_TEST(cmath, cos_at_its_limits) {
  CHECK_SAME(hs::cos(0x1.fffffffffffffp-31), 1.0);
  CHECK_SAME(hs::cos(0x1p-27), 1.0);
  CHECK_SAME(hs::cos(0x1p-26), 0x1.fffffffffffffp-1);
  CHECK_SAME(hs::cos(half_pi), 0x1.1a62633145c07p-54);
  CHECK_SAME(hs::cos(2 * half_pi), -1.0);
  CHECK_SAME(hs::cos(0x1p63), 0x1.82aa375b3c33ep-7);
  // The number that comes closest to an odd multiple of pi / 2.
  CHECK_SAME(hs::cos(0x1.6ac5b262ca1ffp+849), -0x1.14ae72e6ba22fp-61);
}
CONSTEXPR_TEST(cmath, pow_at_its_limits) {
  CHECK_SAME(hs::pow(0x1p-1074, 0.5), 0x1p-537);
  CHECK_SAME(hs::pow(0x1p-1074, -2.0), inf);
  CHECK_SAME(hs::pow(2.0, -1074.0), 0x1p-1074);
  CHECK_SAME(hs::pow(-2.0, -1075.0), -0.0);
  CHECK_SAME(hs::pow(2.0, 1024.0), inf);
  CHECK_SAME(hs::pow(0x1.0000000000001p0, 3e18), 0x1.0502174a9bef1p+961);
  CHECK_SAME(hs::pow(1.5, 1e-300), 1.0);
  CHECK_SAME(hs::pow(0.5, -0x1p-1074), 1.0);
  CHECK_SAME(hs::pow(10.0, -320.0), 0x0.00000000007e8p-1022);
  CHECK_SAME(hs::pow(-1.0, 7.0), -1.0);
  CHECK_SAME(hs::pow(-1.0, 8.0), 1.0);
  CHECK_SAME(hs::pow(-1.0, 0.5), not_a_number);
}

/// What is asked first for a number below 1024.
template <int Quarters>
constexpr auto fast_sine = [](double x) {
  return hs::detail::sine_formula<Quarters>()(hs::detail::count_few_steps(x));
};
// Each row of each table, in a number that leads there. Such a row is only
// right if the others beside it are in their places, too.
TEST(cmath, quick_ways_read_each_row_of_their_tables) {
  using namespace hs::detail;
  for (int i = 0; i < 1024; ++i) {
    const double x = (i + 0.3) * 0x1.921fb54442d18p-8;
    CHECK(knows_its_error(sine_formula<0>(), sine_formula<0>(), x));
    CHECK(knows_its_error(sine_formula<1>(), sine_formula<1>(), x));
    CHECK(knows_its_error(fast_sine<0>, sine_formula<0>(), x));
    CHECK(knows_its_error(fast_sine<1>, sine_formula<1>(), x));
  }
  for (int i = -256; i < 256; ++i) {
    const double x = (i + 0.3) * 0x1.62e42fefa39efp-9;
    CHECK(knows_its_error(exp_formula(), exp_formula(), x));
    CHECK(knows_its_error(WAY(fast_exponential<double>), exp_formula(), x));
  }
  for (unsigned i = 0; i < 512; ++i) {
    const auto x = hs::bit_cast<double>((0x3fe008ULL + (16ULL * i)) << 40U);
    CHECK(knows_its_error(log_formula<0>(), log_formula<0>(), x));
    CHECK(knows_its_error(WAY(fast_log<0, double>), log_formula<0>(), x));
  }
}

TEST(cmath, quick_ways_of_exp_log_and_pow_agree_with_the_exact_ones) {
  using namespace hs::detail;
  const auto minus = [](const auto &x) { return exp_formula()(-x); };
  compare_ways(exp_formula(), exp_formula(), -50, 59);
  compare_ways(minus, minus, -50, 59);
  compare_ways(WAY(fast_exponential<double>), exp_formula(), -50, 59);
  compare_ways([](const auto &x) { return fast_exponential(-x); }, minus, -50,
               59);
  compare_ways(log_formula<0>(), log_formula<0>(), -1022, 2046);
  compare_ways(WAY(fast_log<0, double>), log_formula<0>(), -1022, 2046);
  constexpr double powers[] = {1.7, -0.3, 1e-9};
  for (const double y : powers) {
    compare_ways(pow_formula(), pow_formula(), -30, 60, y);
    compare_ways(WAY(fast_pow<false, double>), pow_formula(), -30, 60, y);
  }
  compare_ways(pow_formula(), pow_formula(), -1, 2, -45.6);
  compare_ways(WAY(fast_pow<true, double>), pow_formula(), -1, 2, -45.6);
}
TEST(cmath, quick_ways_of_sin_and_cos_agree_with_the_exact_ones) {
  using namespace hs::detail;
  compare_ways(sine_formula<0>(), sine_formula<0>(), -27, 1050);
  compare_ways(sine_formula<1>(), sine_formula<1>(), -27, 1050);
  // The error of the first way is as large for a small result as for 1.
  compare_ways<700>(fast_sine<0>, sine_formula<0>(), -8, 18);
  compare_ways(fast_sine<1>, sine_formula<1>(), -8, 18);
}
// A double next to a multiple of a quarter turn, as people write it. Only the
// exact way knew its sine or cosine once, and that takes microseconds. Of the
// 400 it still has to decide one: 29 quarter turns are unusually close.
TEST(cmath, quick_ways_know_the_sine_of_pi) {
  using namespace hs::detail;
  int answers = 0;
  for (int i = 1; i <= 200 && has_plain_doubles(); ++i) {
    const auto x = make_quick(i * 0x1.921fb54442d18p+0);
    double result = 0;
    answers += round_quickly(sine_formula<0>()(x), result) ? 1 : 0;
    answers += round_quickly(sine_formula<1>()(x), result) ? 1 : 0;
  }
  CHECK(answers >= 399 || !has_plain_doubles());
}

namespace {
/// Whether round_power() agrees with the exact way from `low` on, and how often
/// it knows an answer.
template <class T> int compare_powers(T low, T step) {
  using namespace hs::detail;
  int answers = 0;
  for (int i = 0; i < 1000 && has_plain_doubles(); ++i) {
    const T x = low + (static_cast<T>(i) * step);
    T result = 0;
    if (round_power(make_quick(x), result)) {
      ++answers;
      CHECK_SAME(result, find_exactly(exp_formula(), x));
    }
  }
  return has_plain_doubles() ? answers : 1000;
}
} // namespace
// 0, each number of bits that a number below the normal ones can have, and
// infinity.
TEST(cmath, quick_ways_know_powers_that_are_not_normal) {
  CHECK_SAME(compare_powers(-761.0, 0.0612345), 1000);
  CHECK_SAME(compare_powers(690.0, 0.0712345), 1000);
  CHECK_SAME(compare_powers(-205.0F, 0.1234567F), 1000);
  CHECK_SAME(compare_powers(80.0F, 0.1234567F), 1000);
}
CONSTEXPR_TEST(cmath, powers_at_the_largest_number) {
  CHECK_SAME(hs::exp(unknown(0x1.62e42fefa39efp+9)), 0x1.fffffffffff2ap+1023);
  CHECK_SAME(hs::exp(unknown(0x1.62e42fefa39fp+9)), inf);
  CHECK_SAME(hs::pow(unknown(0x1.fffffffffffffp+1023), unknown(1.0)),
             0x1.fffffffffffffp+1023);
  CHECK_SAME(hs::pow(unknown(2.0), unknown(1024.0)), inf);
  CHECK_SAME(hs::pow(unknown(2.0), unknown(-1074.0)), 0x1p-1074);
  CHECK_SAME(hs::pow(unknown(2.0), unknown(-1075.0)), 0.0);
  CHECK_SAME(hs::pow(unknown(0x1.fffffep+127F), unknown(1.0F)),
             0x1.fffffep+127F);
  CHECK_SAME(hs::pow(unknown(2.0F), unknown(-149.0F)), 0x1p-149F);
  CHECK_SAME(hs::pow(unknown(1.5), unknown(1e300)), inf);
  CHECK_SAME(hs::pow(unknown(1.5), unknown(-1e300)), 0.0);
}
TEST(cmath, quick_ways_know_logarithms_of_numbers_that_are_not_normal) {
  using namespace hs::detail;
  constexpr double numbers[] = {0x1p-1074, 0x1.8p-1073, 0x1.23456789abcp-1030,
                                0x0.fffffffffffffp-1022, 0x1p-1022};
  for (const double x : numbers) {
    CHECK(knows_its_error(log_formula<0>(), log_formula<0>(), x));
    CHECK(knows_its_error(pow_formula(), pow_formula(), x, 0.3));
    double result = 0;
    CHECK(round_quickly(log_formula<0>()(make_quick(x)), result) ||
          !has_plain_doubles());
  }
}
CONSTEXPR_TEST(cmath, floats_that_are_exactly_0) {
  CHECK_SAME(hs::log(unknown(1.0F)), 0.0F);
  CHECK_SAME(hs::acos(unknown(1.0F)), 0.0F);
  CHECK_SAME(hs::atan(unknown(-0.0F)), -0.0F);
  CHECK_SAME(hs::atan2(unknown(-0.0F), unknown(2.0F)), -0.0F);
  CHECK_SAME(hs::atan2(unknown(-2.0F), unknown(static_cast<float>(inf))),
             -0.0F);
  CHECK_SAME(hs::atan2(unknown(0.0), unknown(-0.0)), 0x1.921fb54442d18p+1);
}

// Numbers that quick ways once got wrong: where a low part has less bits, the
// sign above 1024, and a y that hides what isn't known.
CONSTEXPR_TEST(cmath, exp_near_the_smallest_normal_number) {
  CHECK_SAME(hs::exp(unknown(-0x1.61ffffffffffdp+9)), 0x1.7c8ab2288d297p-1022);
  CHECK_SAME(hs::exp(unknown(-0x1.61ffffffffffep+9)), 0x1.7c8ab2288cf9ep-1022);
  // Rounded to a multiple of the smallest number, each of these is in the
  // middle between two doubles.
  CHECK_SAME(hs::exp(unknown(-0x1.6190b81bc8aa1p+9)), 0x1.c5e0fa7466c3fp-1021);
  CHECK_SAME(hs::exp(unknown(-0x1.6199fd42d7883p+9)), 0x1.a62b71dea374dp-1021);
  CHECK_SAME(hs::exp(unknown(-0x1.61ac730cd74e2p+9)), 0x1.6d78a6e2ff9cfp-1021);
  CHECK_SAME(hs::exp(unknown(-0x1.61a8ebc101556p+9)), 0x1.77afa93f85d6dp-1021);
}
CONSTEXPR_TEST(cmath, sin_of_large_numbers_has_the_right_sign) {
  CHECK_SAME(hs::sin(unknown(0x1.ffffffffffffcp+1023)), -0x1.a8993a6cab85bp-2);
  CHECK_SAME(hs::sin(unknown(-0x1.ffffffffffffcp+1023)), 0x1.a8993a6cab85bp-2);
  CHECK_SAME(hs::sin(unknown(0x1.ffffffffffffdp+1023)), -0x1.622418cec8ed6p-1);
  CHECK_SAME(hs::sin(unknown(0x1.fffffdffffffdp+127)), -0x1.e800d5d11b41ep-5);
  CHECK_SAME(hs::sin(unknown(0x1p+10F)), -0x1.44ad26p-3F);
  CHECK_SAME(hs::sin(unknown(0x1.fffffcp+127F)), -0x1.48ce58p-1F);
}
CONSTEXPR_TEST(cmath, pow_below_0_with_a_tiny_exponent) {
  CHECK_SAME(hs::pow(unknown(-0x0.0000000000002p-1022),
                     unknown(0x0.0000000000002p-1022)),
             not_a_number);
  CHECK_SAME(hs::pow(unknown(-0x0.0000000000002p-1022),
                     unknown(-0x0.0000000000002p-1022)),
             not_a_number);
  CHECK_SAME(hs::pow(unknown(-0x0.0000000000002p-1022),
                     unknown(0x0.0000000000001p-1022)),
             not_a_number);
  CHECK_SAME(hs::pow(unknown(-0x0.0000000000002p-1022),
                     unknown(-0x0.0000000000001p-1022)),
             not_a_number);
}
// Here the error is a larger part of what a way claims than elsewhere, or once
// was more than that.
TEST(cmath, quick_ways_know_their_errors) {
  using namespace hs::detail;
  CHECK(knows_its_error(sine_formula<0>(), sine_formula<0>(),
                        0x1.01f513a8cff0fp-28));
}

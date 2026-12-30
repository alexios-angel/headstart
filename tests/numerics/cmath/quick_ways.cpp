#include "same_number.hpp"

#include <headstart/bit.hpp>
#include <headstart/cmath.hpp>

// exp, log, sin, cos and pow have a way with doubles, one with whole numbers
// and an exact one. All have to give the same number, so the quick ones have to
// know when they can't say.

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
// for all there is. A compiler that knows the numbers may calculate the results
// itself, and in another way.
namespace {
template <class T> constexpr T unknown(T x) {
  if (__builtin_is_constant_evaluated()) {
    return x;
  }
  const volatile T hidden = x;
  return hidden;
}
} // namespace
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

// The largest numbers that can get into the polynomials don't go over the end
// of their 128 bits. This only runs, because GCC 10 can't read the tables in a
// constant.
TEST(cmath, quick_ways_at_the_end_of_a_table) {
  constexpr unsigned long long all = ~0ULL;
  const auto power = hs::detail::raise_two<double>(all, all, 20, false);
  CHECK(power.high >> 63U == 1 && power.exponent == 4096);
  const auto sine = hs::detail::sine_of<double>({0, all, all});
  CHECK(sine.high >> 63U == 1 || sine.high == 0);
}

// GCC 10 has no quick way in a constant, so these only run, as many as they
// are.
namespace {

/// Asks both ways with bits as random as they come. The numbers are positive
/// and have exponents from `low` on.
template <class T, class Quick, class Exact>
void compare_ways(int low, int exponents, const Quick &quick,
                  const Exact &exact) {
  unsigned long long state = 20261230;
  int answers = 0;
  for (int i = 0; i < 4000; ++i) {
    state = (state * 6364136223846793005U) + 1442695040888963407U;
    const auto exponent = static_cast<unsigned long long>(
        1023 + low + static_cast<int>((state >> 20U) % unsigned(exponents)));
    const auto x = static_cast<T>(hs::bit_cast<double>(
        ((state ^ (state >> 30U)) >> 12U) | (exponent << 52U)));
    T result = 0;
    if (quick(x, result)) {
      ++answers;
      CHECK_SAME(result, exact(x));
    }
  }
  CHECK(answers > 3700);
}
template <class T> void compare_all_ways() {
  constexpr int most = sizeof(T) == 4 ? 7 : 10;
  using hs::detail::exp_quickly;
  compare_ways<T>(
      -60, 60 + most, [](T x, T &to) { return exp_quickly(x, to); },
      [](T x) { return hs::detail::find_exact_exp(x); });
  compare_ways<T>(
      -60, 60 + most, [](T x, T &to) { return exp_quickly(-x, to); },
      [](T x) { return hs::detail::find_exact_exp(-x); });
  compare_ways<T>(
      -100, 200, [](T x, T &to) { return hs::detail::log_quickly(x, to); },
      [](T x) { return hs::detail::find_exact_log(x); });
  compare_ways<T>(
      -40, 160, [](T x, T &to) { return hs::detail::sin_quickly(x, 0, to); },
      [](T x) { return hs::detail::find_exact_sin(x); });
  compare_ways<T>(
      -40, 160, [](T x, T &to) { return hs::detail::sin_quickly(x, 1, to); },
      [](T x) { return hs::detail::find_exact_cos(x); });
  compare_ways<T>(
      -30, 60,
      [](T x, T &to) { return hs::detail::pow_quickly(x, T(1.7), false, to); },
      [](T x) { return hs::detail::find_exact_pow(x, T(1.7), false); });
}

template <bool Large, class T> bool pow_in_doubles(T x, T y, T &to) {
  const double half = hs::detail::upper_half(y);
  return hs::detail::pow_in_doubles<Large>(x, y, half, to);
}
/// The larger number of each pair is the last exponent that the way with
/// doubles takes for a double, or a float.
template <class T> void compare_doubles() {
  using namespace hs::detail;
  constexpr bool small = sizeof(T) == 4;
  compare_ways<T>(
      -50, 50 + (small ? 6 : 9),
      [](T x, T &to) { return exp_in_doubles(x, to); },
      [](T x) { return find_exact_exp(x); });
  compare_ways<T>(
      -50, 50 + (small ? 6 : 9),
      [](T x, T &to) { return exp_in_doubles(-x, to); },
      [](T x) { return find_exact_exp(-x); });
  compare_ways<T>(
      -100, 200, [](T x, T &to) { return log_in_doubles(x, to); },
      [](T x) { return find_exact_log(x); });
  compare_ways<T>(
      -3, 13, [](T x, T &to) { return sin_in_doubles(x, 0, to); },
      [](T x) { return find_exact_sin(x); });
  compare_ways<T>(
      -3, 13, [](T x, T &to) { return sin_in_doubles(-x, 1, to); },
      [](T x) { return find_exact_cos(x); });
}
template <class T> void compare_doubles_for_pow() {
  using hs::detail::find_exact_pow;
  compare_ways<T>(
      -30, 60, [](T x, T &to) { return pow_in_doubles<false>(x, T(1.7), to); },
      [](T x) { return find_exact_pow(x, T(1.7), false); });
  compare_ways<T>(
      -30, 60, [](T x, T &to) { return pow_in_doubles<false>(x, T(-0.3), to); },
      [](T x) { return find_exact_pow(x, T(-0.3), false); });
  compare_ways<T>(
      -1, 2, [](T x, T &to) { return pow_in_doubles<true>(x, T(-45.6), to); },
      [](T x) { return find_exact_pow(x, T(-45.6), false); });
}

} // namespace

TEST(cmath, quick_ways_agree_with_the_exact_ones) {
  compare_all_ways<double>();
  compare_all_ways<float>();
}
// These are only right where a double is calculated as one.
TEST(cmath, doubles_agree_with_the_exact_ways) {
  if (hs::detail::has_plain_doubles()) {
    compare_doubles<double>();
    compare_doubles<float>();
    compare_doubles_for_pow<double>();
    compare_doubles_for_pow<float>();
  }
}

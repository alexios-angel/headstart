#include "same_number.hpp"

#include <headstart/cmath.hpp>
#include <initializer_list>

namespace hd = headstart::detail;

// All functions round a result with at least 200 right bits. Each difference
// here is 0 if nothing is rounded on the way, so it shows how many there are.
namespace {

template <int Words>
constexpr bool is_near_zero(const hd::wide_float<Words> &difference, int bits) {
  return difference.word[0] == 0 || difference.exponent < -bits;
}
template <int Words> constexpr hd::wide_float<Words> wide(double value) {
  return hd::widen<Words>(value);
}

template <int Words> constexpr void check_powers(int bits) {
  constexpr auto one = hd::wide_one<Words>;
  for (const double x : {0.7, 1e-5, -30.3}) {
    const auto power = hd::exponential(wide<Words>(x));
    const auto other = hd::exponential(wide<Words>(-x));
    CHECK(is_near_zero(power * other - one, bits));
    CHECK(is_near_zero(hd::logarithm(power) - wide<Words>(x), bits));
  }
  const auto root = hd::square_root(wide<Words>(1.7));
  CHECK(is_near_zero(root * root - wide<Words>(1.7), bits));
  const auto cube = hd::inverse_root(wide<Words>(1.7), 3);
  CHECK(is_near_zero(cube * cube * cube * wide<Words>(1.7) - one, bits));
}
template <int Words> constexpr void check_angles(int bits) {
  const auto x = wide<Words>(0.7);
  const auto sine = hd::sine(x, false);
  const auto cosine = hd::sine(x, true);
  constexpr auto one = hd::wide_one<Words>;
  CHECK(is_near_zero(sine * sine + cosine * cosine - one, bits));
  CHECK(is_near_zero(hd::angle(sine, cosine) - x, bits));
  CHECK(is_near_zero(hd::angle(one, one) * 2 - hd::half_pi<Words>, bits));
}
template <int Words> constexpr void check_gamma(int bits) {
  const auto five = hd::find_gamma(wide<Words>(5));
  const auto factorial = hd::exponential(five.logarithm) / five.divisor;
  CHECK(is_near_zero(factorial - wide<Words>(24), bits));
  const auto half = hd::find_gamma(wide<Words>(0.5));
  const auto root_pi = hd::exponential(half.logarithm) / half.divisor;
  CHECK(is_near_zero(root_pi * root_pi - hd::half_pi<Words> * 2, bits));
}
// The two ways to the error function meet at 5. The second result is so small
// there that it begins at the 40th bit of the sum.
template <int Words> constexpr void check_error(int bits) {
  const auto five = wide<Words>(5);
  const auto sum = hd::sum_erf(five) + hd::divide_erfc(five);
  CHECK(is_near_zero(sum - hd::wide_one<Words>, bits));
}

} // namespace

CONSTEXPR_TEST(cmath, wide_powers) { check_powers<4>(240); }
CONSTEXPR_TEST(cmath, wide_angles) { check_angles<4>(240); }
CONSTEXPR_TEST(cmath, wide_gamma) { check_gamma<4>(200); }
CONSTEXPR_TEST(cmath, wide_error) { check_error<4>(240); }
// These are for a long double with 113 bits. They only run, because they take
// more steps than clang allows in a constant.
TEST(cmath, wider_powers) { check_powers<6>(360); }
TEST(cmath, wider_angles) { check_angles<6>(360); }
TEST(cmath, wider_gamma) { check_gamma<6>(240); }
TEST(cmath, wider_error) { check_error<6>(360); }

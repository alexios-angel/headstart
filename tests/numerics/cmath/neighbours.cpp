#include "same_number.hpp"

#include <cfloat>
#include <headstart/cmath.hpp>

namespace {

/// From 1 to the next long double. In PowerPC's two doubles there are more
/// between them, but the compiler doesn't know these.
inline constexpr long double long_step = hs::ldexp(1.0L, 1 - LDBL_MANT_DIG);

} // namespace

CONSTEXPR_TEST(cmath, nextafter) {
  CHECK_SAME(hs::nextafter(1.0, 2.0), 0x1.0000000000001p+0);
  CHECK_SAME(hs::nextafter(1.0, 0.0), 0x1.fffffffffffffp-1);
  CHECK_SAME(hs::nextafter(-1.0, 0.0), -0x1.fffffffffffffp-1);
  CHECK_SAME(hs::nextafter(0.0, -1.0), -5e-324);
  CHECK_SAME(hs::nextafter(-0.0, 1.0), 5e-324);
  CHECK_SAME(hs::nextafter(-5e-324, 1.0), -0.0);
  CHECK_SAME(hs::nextafter(0x1p-1022, 0.0), 0x0.fffffffffffffp-1022);
  CHECK_SAME(hs::nextafter(1.7976931348623157e308, inf), inf);
  CHECK_SAME(hs::nextafter(inf, 0.0), 1.7976931348623157e308);
  CHECK_SAME(hs::nextafter(-inf, -inf), -inf);
  CHECK_SAME(hs::nextafter(0.0, -0.0), -0.0);
  CHECK_SAME(hs::nextafter(1.0, not_a_number), not_a_number);
  CHECK_SAME(hs::nextafter(not_a_number, 1.0), not_a_number);
}
CONSTEXPR_TEST(cmath, nextafter_types) {
  CHECK_SAME(hs::nextafterf(1.0F, 2.0F), 0x1.000002p+0F);
  CHECK_SAME(hs::nextafterf(0.0F, 2.0F), 0x1p-149F);
  CHECK_SAME(hs::nextafterl(1.0L, 2.0L), 1.0L + long_step);
  CHECK_SAME(hs::nextafterl(1.0L, 0.0L), 1.0L - (long_step / 2));
}
CONSTEXPR_TEST(cmath, nexttoward) {
  CHECK_SAME(hs::nexttoward(1.0, 2.0L), 0x1.0000000000001p+0);
  CHECK_SAME(hs::nexttoward(1.0F, 1.0L - long_step), 0x1.fffffep-1F);
  CHECK_SAME(hs::nexttoward(0.0, -0.0L), -0.0);
  CHECK_SAME(hs::nexttowardf(1.0F, 1.0L + long_step), 0x1.000002p+0F);
  CHECK_SAME(hs::nexttowardl(1.0L, 2.0L), 1.0L + long_step);
}
CONSTEXPR_TEST(cmath, copysign) {
  CHECK_SAME(hs::copysign(1.5, -2.0), -1.5);
  CHECK_SAME(hs::copysign(-1.5, 0.0), 1.5);
  CHECK_SAME(hs::copysign(inf, -0.0), -inf);
  CHECK(hs::signbit(hs::copysign(not_a_number, -1.0)));
  CHECK_SAME(hs::copysignf(0.0F, -1.0F), -0.0F);
  CHECK_SAME(hs::copysignl(-2.0L, 1.0L), 2.0L);
}
CONSTEXPR_TEST(cmath, fabs) {
  CHECK_SAME(hs::fabs(-1.5), 1.5);
  CHECK_SAME(hs::fabs(-0.0), 0.0);
  CHECK_SAME(hs::fabs(-inf), inf);
  CHECK(!hs::signbit(hs::fabs(-not_a_number)));
  CHECK_SAME(hs::fabsf(-1.5F), 1.5F);
  CHECK_SAME(hs::fabsl(-1.5L), 1.5L);
}
CONSTEXPR_TEST(cmath, abs) {
  CHECK_EQ(hs::abs(-5), 5);
  CHECK_EQ(hs::abs(-5L), 5L);
  CHECK_EQ(hs::abs(-5000000000LL), 5000000000LL);
  CHECK_EQ(hs::abs(static_cast<short>(-5)), 5);
  CHECK_SAME(hs::abs(-0.0F), 0.0F);
  CHECK_SAME(hs::abs(-1.5), 1.5);
  CHECK_SAME(hs::abs(-1.5L), 1.5L);
}
// A missing number is a NaN.
CONSTEXPR_TEST(cmath, fmax) {
  CHECK_SAME(hs::fmax(1.0, 2.0), 2.0);
  CHECK_SAME(hs::fmax(-1.0, -2.0), -1.0);
  CHECK_SAME(hs::fmax(not_a_number, -2.0), -2.0);
  CHECK_SAME(hs::fmax(-2.0, not_a_number), -2.0);
  CHECK_SAME(hs::fmax(not_a_number, not_a_number), not_a_number);
  CHECK_SAME(hs::fmax(-inf, 1.0), 1.0);
  CHECK_SAME(hs::fmaxf(1.0F, 2.0F), 2.0F);
  CHECK_SAME(hs::fmaxl(1.0L, 2.0L), 2.0L);
}
// One that has to be noticed isn't missing. GCC 10 can't see that in a
// constant, and an i386 passes it on as one of the others.
#if HEADSTART_GCC != 10 && !defined(__i386__)
CONSTEXPR_TEST(cmath, fmax_of_a_loud_nan) {
  constexpr double loud = __builtin_nans("");
  CHECK_SAME(hs::fmax(loud, 1.0), not_a_number);
  CHECK_SAME(hs::fmax(1.0, loud), not_a_number);
  CHECK_SAME(hs::fmin(loud, 1.0), not_a_number);
}
#endif
CONSTEXPR_TEST(cmath, fmin) {
  CHECK_SAME(hs::fmin(1.0, 2.0), 1.0);
  CHECK_SAME(hs::fmin(-1.0, -2.0), -2.0);
  CHECK_SAME(hs::fmin(not_a_number, 2.0), 2.0);
  CHECK_SAME(hs::fmin(2.0, not_a_number), 2.0);
  CHECK_SAME(hs::fmin(not_a_number, not_a_number), not_a_number);
  CHECK_SAME(hs::fmin(inf, 1.0), 1.0);
  CHECK_SAME(hs::fminf(1.0F, 2.0F), 1.0F);
  CHECK_SAME(hs::fminl(1.0L, 2.0L), 1.0L);
}
CONSTEXPR_TEST(cmath, fdim) {
  CHECK_SAME(hs::fdim(5.0, 3.0), 2.0);
  CHECK_SAME(hs::fdim(3.0, 5.0), 0.0);
  CHECK_SAME(hs::fdim(inf, inf), 0.0);
  CHECK_SAME(hs::fdim(inf, 1.0), inf);
  CHECK_SAME(hs::fdim(1.0, not_a_number), not_a_number);
  CHECK_SAME(hs::fdimf(5.0F, 3.0F), 2.0F);
  CHECK_SAME(hs::fdiml(5.0L, 3.0L), 2.0L);
}

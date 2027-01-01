#include "same_number.hpp"

#include <cfloat>
#include <headstart/bit.hpp>
#include <headstart/cmath.hpp>
#include <math.h>

namespace {

inline constexpr float small_float = 0x1p-149F;

} // namespace

CONSTEXPR_TEST(cmath, fpclassify) {
  CHECK_EQ(hs::fpclassify(not_a_number), FP_NAN);
  CHECK_EQ(hs::fpclassify(-inf), FP_INFINITE);
  CHECK_EQ(hs::fpclassify(-0.0), FP_ZERO);
  CHECK_EQ(hs::fpclassify(-5e-324), FP_SUBNORMAL);
  CHECK_EQ(hs::fpclassify(0x0.fffffffffffffp-1022), FP_SUBNORMAL);
  CHECK_EQ(hs::fpclassify(0x1p-1022), FP_NORMAL);
  CHECK_EQ(hs::fpclassify(1.7976931348623157e308), FP_NORMAL);
  CHECK_EQ(hs::fpclassify(small_float), FP_SUBNORMAL);
  CHECK_EQ(hs::fpclassify(static_cast<double>(small_float)), FP_NORMAL);
  CHECK_EQ(hs::fpclassify(LDBL_MIN), FP_NORMAL);
  CHECK_EQ(hs::fpclassify(LDBL_MIN / 2), FP_SUBNORMAL);
  CHECK_EQ(hs::fpclassify(5), FP_NORMAL);
}
CONSTEXPR_TEST(cmath, kinds_of_numbers) {
  CHECK(hs::isfinite(0.0) && hs::isfinite(-1.7976931348623157e308));
  CHECK(!hs::isfinite(-inf) && !hs::isfinite(not_a_number));
  CHECK(hs::isinf(inf) && hs::isinf(-inf));
  CHECK(!hs::isinf(1.7976931348623157e308) && !hs::isinf(not_a_number));
  CHECK(hs::isnan(not_a_number) && !hs::isnan(inf) && !hs::isnan(0.0));
  CHECK(hs::isnormal(-1.0) && hs::isnormal(0x1p-1022));
  CHECK(!hs::isnormal(0.0) && !hs::isnormal(5e-324));
  CHECK(!hs::isnormal(inf) && !hs::isnormal(not_a_number));
  CHECK(hs::isfinite(7) && !hs::isinf(7) && !hs::isnan(7) && hs::isnormal(7));
}
CONSTEXPR_TEST(cmath, signbit) {
  CHECK(hs::signbit(-1.0) && hs::signbit(-0.0) && hs::signbit(-inf));
  CHECK(!hs::signbit(1.0) && !hs::signbit(0.0) && !hs::signbit(inf));
  CHECK(hs::signbit(-0.0F) && !hs::signbit(0.0F));
  CHECK(hs::signbit(-0.0L) && !hs::signbit(0.0L));
  CHECK(hs::signbit(-5) && !hs::signbit(5));
}
CONSTEXPR_TEST(cmath, comparisons) {
  CHECK(hs::isgreater(2.0, 1.0) && !hs::isgreater(1.0, 1.0));
  CHECK(hs::isgreaterequal(1.0, 1.0) && !hs::isgreaterequal(1.0, 2.0));
  CHECK(hs::isless(1.0, 2.0) && !hs::isless(1.0, 1.0));
  CHECK(hs::islessequal(1.0, 1.0) && !hs::islessequal(2.0, 1.0));
  CHECK(hs::islessgreater(1.0, 2.0) && hs::islessgreater(2.0, 1.0));
  CHECK(!hs::islessgreater(1.0, 1.0) && !hs::isunordered(1.0, 2.0));
  CHECK(hs::isless(1, 2.5F) && hs::isgreater(2.5L, 2));
}
CONSTEXPR_TEST(cmath, comparisons_with_nan) {
  CHECK(!hs::isgreater(not_a_number, 1.0));
  CHECK(!hs::isgreater(1.0, not_a_number));
  CHECK(!hs::isgreaterequal(not_a_number, 1.0));
  CHECK(!hs::isgreaterequal(1.0, not_a_number));
  CHECK(!hs::isless(not_a_number, 1.0));
  CHECK(!hs::isless(1.0, not_a_number));
  CHECK(!hs::islessequal(not_a_number, 1.0));
  CHECK(!hs::islessequal(1.0, not_a_number));
  CHECK(!hs::islessgreater(not_a_number, 1.0));
  CHECK(!hs::islessgreater(1.0, not_a_number));
  CHECK(hs::isunordered(not_a_number, 1.0));
  CHECK(hs::isunordered(1.0, not_a_number));
}
#if HEADSTART_MSVC
// See docs/not-constexpr.md. When this fails, the compiler has learned it.
static_assert(not_a_number < 1.0 && 1.0 < not_a_number);
#endif
CONSTEXPR_TEST(cmath, nan) {
  CHECK_SAME(hs::nan(""), not_a_number);
  CHECK(hs::isnan(hs::nanf("1")) && hs::isnan(hs::nanl("0x12")));
  CHECK(!hs::signbit(hs::nan("5")));
}
#if HEADSTART_GCC != 10
// The text is a number with base 10, 8 or 16. Any other text counts as 0.
CONSTEXPR_TEST(cmath, nan_with_a_number) {
  const auto bits = [](const char *text) {
    return hs::bit_cast<unsigned long long>(hs::nan(text));
  };
  CHECK_EQ(bits("17"), 0x7ff8000000000011ULL);
  CHECK_EQ(bits("010"), 0x7ff8000000000008ULL);
  CHECK_EQ(bits("0x1F"), 0x7ff800000000001fULL);
  CHECK_EQ(bits("1z"), 0x7ff8000000000000ULL);
}
#endif
CONSTEXPR_TEST(cmath, macros) {
  CHECK_SAME(double{HUGE_VAL}, inf);
  CHECK(hs::isinf(HUGE_VALF) && hs::isinf(HUGE_VALL) && hs::isinf(INFINITY));
  CHECK(hs::isnan(NAN));
}
// What the C library says for numbers without an exponent.
CONSTEXPR_TEST(cmath, ilogb_without_exponent) {
  CHECK_EQ(hs::ilogb(0.0), FP_ILOGB0);
  CHECK_EQ(hs::ilogb(not_a_number), FP_ILOGBNAN);
}

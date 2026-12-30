#include "same_number.hpp"

#include <headstart/cmath.hpp>

// The values are those of GNU MPFR, which returns the nearest number.
CONSTEXPR_TEST(cmath, sin) {
  CHECK_EQ(hs::sin(1.0), 0x1.aed548f090ceep-1);
  CHECK_EQ(hs::sin(-0.5), -0x1.eaee8744b05fp-2);
  CHECK_EQ(hs::sin(3.141592653589793), 0x1.1a62633145c07p-53);
  CHECK_EQ(hs::sin(0x1.6ac5b262ca1ffp+849), 0x1p+0);
  CHECK_EQ(hs::sin(1e-300), 0x1.56e1fc2f8f359p-997);
  CHECK_EQ(hs::sin(710.0), 0x1.f9bd0303f6fafp-15);
  CHECK_EQ(hs::sinf(1.0F), 0x1.aed548p-1F);
  CHECK_EQ(hs::sinl(1.0L), 0x1.aed548f090cee0418dd3d2138a1e78p-1L);
}
CONSTEXPR_TEST(cmath, sin_special) {
  CHECK_SAME(hs::sin(0.0), 0.0);
  CHECK_SAME(hs::sin(-0.0), -0.0);
  CHECK_SAME(hs::sin(inf), not_a_number);
  CHECK_SAME(hs::sin(-inf), not_a_number);
  CHECK_SAME(hs::sin(not_a_number), not_a_number);
}
CONSTEXPR_TEST(cmath, cos) {
  CHECK_EQ(hs::cos(1.0), 0x1.14a280fb5068cp-1);
  CHECK_EQ(hs::cos(-0.5), 0x1.c1528065b7d5p-1);
  CHECK_EQ(hs::cos(1.5707963267948966), 0x1.1a62633145c07p-54);
  CHECK_EQ(hs::cos(0x1.6ac5b262ca1ffp+849), -0x1.14ae72e6ba22fp-61);
  CHECK_EQ(hs::cos(1e-300), 0x1p+0);
  CHECK_EQ(hs::cos(710.0), 0x1.fffffff06393p-1);
  CHECK_EQ(hs::cosf(1.0F), 0x1.14a28p-1F);
  CHECK_EQ(hs::cosl(1.0L), 0x1.14a280fb5068b923848cdb2ed0e37ap-1L);
}
CONSTEXPR_TEST(cmath, cos_special) {
  CHECK_SAME(hs::cos(0.0), 1.0);
  CHECK_SAME(hs::cos(-0.0), 1.0);
  CHECK_SAME(hs::cos(inf), not_a_number);
  CHECK_SAME(hs::cos(-inf), not_a_number);
  CHECK_SAME(hs::cos(not_a_number), not_a_number);
}
CONSTEXPR_TEST(cmath, tan) {
  CHECK_EQ(hs::tan(1.0), 0x1.8eb245cbee3a6p+0);
  CHECK_EQ(hs::tan(-0.5), -0x1.17b4f5bf3474ap-1);
  CHECK_EQ(hs::tan(1.5707963267948966), 0x1.d02967c31cdb5p+53);
  CHECK_EQ(hs::tan(1e22), -0x1.a0f79c1b6b257p+0);
  CHECK_EQ(hs::tan(1e-300), 0x1.56e1fc2f8f359p-997);
  CHECK_EQ(hs::tanf(1.0F), 0x1.8eb246p+0F);
  CHECK_EQ(hs::tanl(1.0L), 0x1.8eb245cbee3a5b8acc7d41323140b4p+0L);
}
CONSTEXPR_TEST(cmath, tan_special) {
  CHECK_SAME(hs::tan(0.0), 0.0);
  CHECK_SAME(hs::tan(-0.0), -0.0);
  CHECK_SAME(hs::tan(inf), not_a_number);
  CHECK_SAME(hs::tan(-inf), not_a_number);
  CHECK_SAME(hs::tan(not_a_number), not_a_number);
}

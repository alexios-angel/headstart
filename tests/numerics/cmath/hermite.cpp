#include "same_number.hpp"

#include <headstart/cmath.hpp>

// The values were calculated with fractions, and rounded at the end.
CONSTEXPR_TEST(cmath, hermite) {
  CHECK_EQ(hs::hermite(3, 0.5), -0x1.4000000000000p+2);
  CHECK_EQ(hs::hermite(5, -1.25), 0x1.0360000000000p+6);
  CHECK_EQ(hs::hermite(20, 0.1), 0x1.f739ab4bea13ap+38);
  CHECK_EQ(hs::hermite(127, 12.5), -0x1.b4883d453cc06p+528);
  CHECK_EQ(hs::hermitef(7, 0.75F), -144.3515625F);
  CHECK_EQ(hs::hermitel(7, 0.75L), -144.3515625L);
}
CONSTEXPR_TEST(cmath, hermite_special) {
  CHECK_SAME(hs::hermite(0, 5.0), 1.0);
  CHECK_SAME(hs::hermite(1, 5.0), 10.0);
  CHECK_SAME(hs::hermite(2, 1), 2.0);
  CHECK_SAME(hs::hermite(3, -inf), -inf);
  CHECK_SAME(hs::hermite(4, -inf), inf);
  CHECK_SAME(hs::hermite(3, not_a_number), not_a_number);
  CHECK_SAME(hs::hermite(127, 1e300), inf);
}

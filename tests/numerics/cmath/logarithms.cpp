#include "same_number.hpp"

#include <headstart/cmath.hpp>

// The values are those of GNU MPFR, which returns the nearest number.
CONSTEXPR_TEST(cmath, log) {
  CHECK_EQ(hs::log(2.0), 0x1.62e42fefa39efp-1);
  CHECK_EQ(hs::log(0.1), -0x1.26bb1bbb55515p+1);
  CHECK_EQ(hs::log(1.0000001), 0x1.ad7f2847b6492p-24);
  CHECK_EQ(hs::log(5e-324), -0x1.74385446d71c3p+9);
  CHECK_EQ(hs::log(1e300), 0x1.5963447f87fb5p+9);
  CHECK_EQ(hs::logf(3.0F), 0x1.193ea8p+0F);
  CHECK_EQ(hs::logl(3.0L), 0x1.193ea7aad030a976a4198d55053b7dp+0L);
}
CONSTEXPR_TEST(cmath, log_special) {
  CHECK_SAME(hs::log(1.0), 0.0);
  CHECK_SAME(hs::log(0.0), -inf);
  CHECK_SAME(hs::log(-0.0), -inf);
  CHECK_SAME(hs::log(inf), inf);
  CHECK_SAME(hs::log(-1.0), not_a_number);
  CHECK_SAME(hs::log(-inf), not_a_number);
  CHECK_SAME(hs::log(not_a_number), not_a_number);
}
CONSTEXPR_TEST(cmath, log2) {
  CHECK_EQ(hs::log2(3.0), 0x1.95c01a39fbd68p+0);
  CHECK_EQ(hs::log2(0x1p-1074), -0x1.0c8p+10);
  CHECK_EQ(hs::log2(1.0000001), 0x1.35d0fea5fccb7p-23);
  CHECK_EQ(hs::log2(0.1), -0x1.a934f0979a371p+1);
  CHECK_EQ(hs::log2(1048576.0), 0x1.4p+4);
  CHECK_EQ(hs::log2f(3.0F), 0x1.95c01ap+0F);
  CHECK_EQ(hs::log2l(3.0L), 0x1.95c01a39fbd6879fa00b120a068baep+0L);
}
CONSTEXPR_TEST(cmath, log2_special) {
  CHECK_SAME(hs::log2(1.0), 0.0);
  CHECK_SAME(hs::log2(0.0), -inf);
  CHECK_SAME(hs::log2(-0.0), -inf);
  CHECK_SAME(hs::log2(inf), inf);
  CHECK_SAME(hs::log2(-1.0), not_a_number);
  CHECK_SAME(hs::log2(not_a_number), not_a_number);
}
CONSTEXPR_TEST(cmath, log10) {
  CHECK_EQ(hs::log10(1000.0), 0x1.8p+1);
  CHECK_EQ(hs::log10(2.0), 0x1.34413509f79ffp-2);
  CHECK_EQ(hs::log10(1e22), 0x1.6p+4);
  CHECK_EQ(hs::log10(0.1), -0x1p+0);
  CHECK_EQ(hs::log10(1.0000001), 0x1.750e5ca0b1098p-25);
  CHECK_EQ(hs::log10f(3.0F), 0x1.e8927ap-2F);
  CHECK_EQ(hs::log10l(3.0L), 0x1.e8927964fd5fd08c30343a821a241ep-2L);
}
CONSTEXPR_TEST(cmath, log10_special) {
  CHECK_SAME(hs::log10(1.0), 0.0);
  CHECK_SAME(hs::log10(0.0), -inf);
  CHECK_SAME(hs::log10(-0.0), -inf);
  CHECK_SAME(hs::log10(inf), inf);
  CHECK_SAME(hs::log10(-1.0), not_a_number);
  CHECK_SAME(hs::log10(not_a_number), not_a_number);
}
CONSTEXPR_TEST(cmath, log1p) {
  CHECK_EQ(hs::log1p(1.0), 0x1.62e42fefa39efp-1);
  CHECK_EQ(hs::log1p(1e-20), 0x1.79ca10c924223p-67);
  CHECK_EQ(hs::log1p(-0.5), -0x1.62e42fefa39efp-1);
  CHECK_EQ(hs::log1p(-0.9999999), -0x1.01e3b8440ed2fp+4);
  CHECK_EQ(hs::log1p(1e300), 0x1.5963447f87fb5p+9);
  CHECK_EQ(hs::log1pf(0.1F), 0x1.8663f8p-4F);
  CHECK_EQ(hs::log1pl(0.125L), 0x1.e27076e2af2e5e9ea87ffe1fe9e156p-4L);
}
CONSTEXPR_TEST(cmath, log1p_special) {
  CHECK_SAME(hs::log1p(0.0), 0.0);
  CHECK_SAME(hs::log1p(-0.0), -0.0);
  CHECK_SAME(hs::log1p(-1.0), -inf);
  CHECK_SAME(hs::log1p(inf), inf);
  CHECK_SAME(hs::log1p(-1.5), not_a_number);
  CHECK_SAME(hs::log1p(-inf), not_a_number);
  CHECK_SAME(hs::log1p(not_a_number), not_a_number);
}

#include "same_number.hpp"

#include <headstart/cmath.hpp>

// The values are those of GNU MPFR, which returns the nearest number.
CONSTEXPR_TEST(cmath, sinh) {
  CHECK_EQ(hs::sinh(1.0), 0x1.2cd9fc44eb982p+0);
  CHECK_EQ(hs::sinh(-0.001), -0x1.0624e00c1c9e3p-10);
  CHECK_EQ(hs::sinh(710.0), 0x1.3e21a464507f9p+1023);
  CHECK_EQ(hs::sinh(1e-300), 0x1.56e1fc2f8f359p-997);
  CHECK_EQ(hs::sinhf(0.1F), 0x1.9a4874p-4F);
  CHECK_EQ(hs::sinhl(0.125L), 0x1.00aaccd00d2f0d82badd7396c43909p-3L);
}
CONSTEXPR_TEST(cmath, sinh_special) {
  CHECK_SAME(hs::sinh(0.0), 0.0);
  CHECK_SAME(hs::sinh(-0.0), -0.0);
  CHECK_SAME(hs::sinh(inf), inf);
  CHECK_SAME(hs::sinh(-inf), -inf);
  CHECK_SAME(hs::sinh(not_a_number), not_a_number);
  CHECK_SAME(hs::sinh(-711.0), -inf);
  CHECK_SAME(hs::sinh(1e300), inf);
}
CONSTEXPR_TEST(cmath, cosh) {
  CHECK_EQ(hs::cosh(1.0), 0x1.8b07551d9f55p+0);
  CHECK_EQ(hs::cosh(-0.001), 0x1.000008637bdc1p+0);
  CHECK_EQ(hs::cosh(710.0), 0x1.3e21a464507f9p+1023);
  CHECK_EQ(hs::coshf(0.1F), 0x1.0147f4p+0F);
  CHECK_EQ(hs::coshl(0.125L), 0x1.0200aac16db6edec960cd51207e46cp+0L);
}
CONSTEXPR_TEST(cmath, cosh_special) {
  CHECK_SAME(hs::cosh(0.0), 1.0);
  CHECK_SAME(hs::cosh(-0.0), 1.0);
  CHECK_SAME(hs::cosh(inf), inf);
  CHECK_SAME(hs::cosh(-inf), inf);
  CHECK_SAME(hs::cosh(not_a_number), not_a_number);
  CHECK_SAME(hs::cosh(-711.0), inf);
  CHECK_SAME(hs::cosh(1e300), inf);
}
CONSTEXPR_TEST(cmath, tanh) {
  CHECK_EQ(hs::tanh(1.0), 0x1.85efab514f394p-1);
  CHECK_EQ(hs::tanh(-0.001), -0x1.0624d77516ce2p-10);
  CHECK_EQ(hs::tanh(20.0), 0x1p+0);
  CHECK_EQ(hs::tanh(1e-300), 0x1.56e1fc2f8f359p-997);
  CHECK_EQ(hs::tanhf(0.1F), 0x1.983d78p-4F);
  CHECK_EQ(hs::tanhl(0.125L), 0x1.fd5992bc4b834fc0af6ac8eff7d81p-4L);
}
CONSTEXPR_TEST(cmath, tanh_special) {
  CHECK_SAME(hs::tanh(0.0), 0.0);
  CHECK_SAME(hs::tanh(-0.0), -0.0);
  CHECK_SAME(hs::tanh(inf), 1.0);
  CHECK_SAME(hs::tanh(-inf), -1.0);
  CHECK_SAME(hs::tanh(not_a_number), not_a_number);
}
CONSTEXPR_TEST(cmath, asinh) {
  CHECK_EQ(hs::asinh(1.0), 0x1.c34366179d427p-1);
  CHECK_EQ(hs::asinh(-0.001), -0x1.0624da5218b95p-10);
  CHECK_EQ(hs::asinh(1e300), 0x1.59bbfd8b83e44p+9);
  CHECK_EQ(hs::asinh(1e-300), 0x1.56e1fc2f8f359p-997);
  CHECK_EQ(hs::asinhf(0.1F), 0x1.98eb9ep-4F);
  CHECK_EQ(hs::asinhl(0.125L), 0x1.fead0b6996972d06058e3eb12c9381p-4L);
}
CONSTEXPR_TEST(cmath, asinh_special) {
  CHECK_SAME(hs::asinh(0.0), 0.0);
  CHECK_SAME(hs::asinh(-0.0), -0.0);
  CHECK_SAME(hs::asinh(inf), inf);
  CHECK_SAME(hs::asinh(-inf), -inf);
  CHECK_SAME(hs::asinh(not_a_number), not_a_number);
}
CONSTEXPR_TEST(cmath, acosh) {
  CHECK_EQ(hs::acosh(2.0), 0x1.5124271980435p+0);
  CHECK_EQ(hs::acosh(1.0000001), 0x1.d4effc065cae4p-12);
  CHECK_EQ(hs::acosh(1e300), 0x1.59bbfd8b83e44p+9);
  CHECK_EQ(hs::acoshf(3.0F), 0x1.c34366p+0F);
  CHECK_EQ(hs::acoshl(3.0L), 0x1.c34366179d426cc1b1f33d1ba4a315p+0L);
}
CONSTEXPR_TEST(cmath, acosh_special) {
  CHECK_SAME(hs::acosh(1.0), 0.0);
  CHECK_SAME(hs::acosh(inf), inf);
  CHECK_SAME(hs::acosh(0.5), not_a_number);
  CHECK_SAME(hs::acosh(-inf), not_a_number);
  CHECK_SAME(hs::acosh(not_a_number), not_a_number);
}
CONSTEXPR_TEST(cmath, atanh) {
  CHECK_EQ(hs::atanh(0.5), 0x1.193ea7aad030bp-1);
  CHECK_EQ(hs::atanh(-0.001), -0x1.0624e2e91ed17p-10);
  CHECK_EQ(hs::atanh(0.9999999), 0x1.0cfad9b61ff69p+3);
  CHECK_EQ(hs::atanh(1e-300), 0x1.56e1fc2f8f359p-997);
  CHECK_EQ(hs::atanhf(0.1F), 0x1.9af93ep-4F);
  CHECK_EQ(hs::atanhl(0.125L), 0x1.015891c9eaef7699467a0f6b916c65p-3L);
}
CONSTEXPR_TEST(cmath, atanh_special) {
  CHECK_SAME(hs::atanh(0.0), 0.0);
  CHECK_SAME(hs::atanh(-0.0), -0.0);
  CHECK_SAME(hs::atanh(1.0), inf);
  CHECK_SAME(hs::atanh(-1.0), -inf);
  CHECK_SAME(hs::atanh(1.5), not_a_number);
  CHECK_SAME(hs::atanh(-inf), not_a_number);
  CHECK_SAME(hs::atanh(not_a_number), not_a_number);
}

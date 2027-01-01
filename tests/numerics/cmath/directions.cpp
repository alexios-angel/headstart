// needs: googlemock
#include "same_number.hpp"

#include <cfenv>
#include <initializer_list>

// These only run, because a constant knows no other direction of rounding than
// the usual one.
namespace {

template <class T> struct gamma_row {
  T x;
  T gamma;
  T logarithm;
};
// From GNU MPFR. The last ones are close to a whole number.
constexpr gamma_row<double> doubles[] = {
    {1e-300, 0x1.7e43c8800759bp+996, 0x1.5963447f87fb5p+9},
    {-1e-300, -0x1.7e43c8800759bp+996, 0x1.5963447f87fb5p+9},
    {1e-10, 0x1.2a05f1ffb61ddp+33, 0x1.7069e2aa26ae4p+4},
    {-1e-10, -0x1.2a05f20049e23p+33, 0x1.7069e2aa2e9d2p+4},
    {0.25, 0x1.d013fc47eeeeap+1, 0x1.49bbd81c16efbp+0},
    {-0.25, -0x1.39b4e8b50f62cp+2, 0x1.96ee685defb2dp+0},
    {0.4999999999, 0x1.c5bf891ccd9e7p+0, 0x1.250d049029e3ap-1},
    {-0.5000000001, -0x1.c5bf891b47da3p+1, 0x1.43f89a3f0ada5p+0},
    {-0.9999999999, -0x1.2a05f06282734p+33, 0x1.7069e293f7ad8p+4},
    {-1.0000000001, 0x1.2a05f0621637bp+33, 0x1.7069e293f1de0p+4},
    {-2.9999999999, -0x1.8d5d4083e6d29p+30, 0x1.53bed699d3478p+4},
    {1.0000000001, 0x1.ffffffff8111ap-1, -0x1.fbb96c64347a7p-35},
};
constexpr gamma_row<float> floats[] = {
    {1e-30F, 0x1.93e594p+99F, 0x1.144f6ap+6F},
    {-1e-30F, -0x1.93e594p+99F, 0x1.144f6ap+6F},
    {1e-5F, 0x1.869f6cp+16F, 0x1.7069d6p+3F},
    {-0.25F, -0x1.39b4e8p+2F, 0x1.96ee68p+0F},
    {-1.0001F, 0x1.386f58p+13F, 0x1.26b968p+3F},
};
template <class T, int Count>
void compare_gamma(const gamma_row<T> (&rows)[Count]) {
  for (const auto &row : rows) {
    const volatile T x = row.x;
    const volatile T gamma = hs::tgamma(T(x));
    const volatile T logarithm = hs::lgamma(T(x));
    CHECK_EQ(T(gamma), row.gamma);
    CHECK_EQ(T(logarithm), row.logarithm);
  }
}

} // namespace

TEST(cmath, gamma_in_each_direction) {
  for (const int direction :
       {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO}) {
    std::fesetround(direction);
    compare_gamma(doubles);
    compare_gamma(floats);
  }
  std::fesetround(FE_TONEAREST);
}

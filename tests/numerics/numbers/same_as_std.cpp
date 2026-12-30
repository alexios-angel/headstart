// needs: c++20
#include "check.hpp"

#include <headstart/numbers.hpp>
#include <numbers>
#if __has_include(<stdfloat>)
#include <stdfloat>
#endif

namespace hn = headstart::numbers;

#ifdef __cpp_lib_math_constants
namespace {

template <class T> constexpr void compare_values() {
  CHECK_EQ(hn::e_v<T>, std::numbers::e_v<T>);
  CHECK_EQ(hn::log2e_v<T>, std::numbers::log2e_v<T>);
  CHECK_EQ(hn::log10e_v<T>, std::numbers::log10e_v<T>);
  CHECK_EQ(hn::pi_v<T>, std::numbers::pi_v<T>);
  CHECK_EQ(hn::inv_pi_v<T>, std::numbers::inv_pi_v<T>);
  CHECK_EQ(hn::inv_sqrtpi_v<T>, std::numbers::inv_sqrtpi_v<T>);
  CHECK_EQ(hn::ln2_v<T>, std::numbers::ln2_v<T>);
  CHECK_EQ(hn::ln10_v<T>, std::numbers::ln10_v<T>);
  CHECK_EQ(hn::sqrt2_v<T>, std::numbers::sqrt2_v<T>);
  CHECK_EQ(hn::sqrt3_v<T>, std::numbers::sqrt3_v<T>);
  CHECK_EQ(hn::inv_sqrt3_v<T>, std::numbers::inv_sqrt3_v<T>);
  CHECK_EQ(hn::egamma_v<T>, std::numbers::egamma_v<T>);
  CHECK_EQ(hn::phi_v<T>, std::numbers::phi_v<T>);
}

} // namespace

CONSTEXPR_TEST(numbers, std_float) { compare_values<float>(); }
CONSTEXPR_TEST(numbers, std_double) { compare_values<double>(); }
CONSTEXPR_TEST(numbers, std_long_double) { compare_values<long double>(); }

#if defined(__cpp_lib_math_constants) && HEADSTART_GCC >= 13
#ifdef __STDCPP_FLOAT16_T__
CONSTEXPR_TEST(numbers, std_float16) { compare_values<std::float16_t>(); }
#endif
#ifdef __STDCPP_BFLOAT16_T__
CONSTEXPR_TEST(numbers, std_bfloat16) { compare_values<std::bfloat16_t>(); }
#endif
#ifdef __STDCPP_FLOAT128_T__
CONSTEXPR_TEST(numbers, std_float128) { compare_values<std::float128_t>(); }
#endif
#endif
#endif

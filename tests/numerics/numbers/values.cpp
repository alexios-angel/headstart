#include "check.hpp"

#include <headstart/numbers.hpp>

namespace hn = headstart::numbers;

namespace {

// More digits than a long double of any system has.
template <class T> constexpr void check_values() {
  CHECK_EQ(hn::e_v<T>, T(2.71828182845904523536028747135266249776L));
  CHECK_EQ(hn::log2e_v<T>, T(1.44269504088896340735992468100189213743L));
  CHECK_EQ(hn::log10e_v<T>, T(0.434294481903251827651128918916605082294L));
  CHECK_EQ(hn::pi_v<T>, T(3.14159265358979323846264338327950288420L));
  CHECK_EQ(hn::inv_pi_v<T>, T(0.318309886183790671537767526745028724069L));
  CHECK_EQ(hn::inv_sqrtpi_v<T>, T(0.564189583547756286948079451560772585844L));
  CHECK_EQ(hn::ln2_v<T>, T(0.693147180559945309417232121458176568076L));
  CHECK_EQ(hn::ln10_v<T>, T(2.30258509299404568401799145468436420760L));
  CHECK_EQ(hn::sqrt2_v<T>, T(1.41421356237309504880168872420969807857L));
  CHECK_EQ(hn::sqrt3_v<T>, T(1.73205080756887729352744634150587236694L));
  CHECK_EQ(hn::inv_sqrt3_v<T>, T(0.577350269189625764509148780501957455648L));
  CHECK_EQ(hn::egamma_v<T>, T(0.577215664901532860606512090082402431042L));
  CHECK_EQ(hn::phi_v<T>, T(1.61803398874989484820458683436563811772L));
}

} // namespace

CONSTEXPR_TEST(numbers, float) { check_values<float>(); }
CONSTEXPR_TEST(numbers, double) { check_values<double>(); }
CONSTEXPR_TEST(numbers, long_double) { check_values<long double>(); }
CONSTEXPR_TEST(numbers, const_double) { check_values<const double>(); }

CONSTEXPR_TEST(numbers, without_a_type) {
  CHECK_EQ(hn::e, hn::e_v<double>);
  CHECK_EQ(hn::log2e, hn::log2e_v<double>);
  CHECK_EQ(hn::log10e, hn::log10e_v<double>);
  CHECK_EQ(hn::pi, hn::pi_v<double>);
  CHECK_EQ(hn::inv_pi, hn::inv_pi_v<double>);
  CHECK_EQ(hn::inv_sqrtpi, hn::inv_sqrtpi_v<double>);
  CHECK_EQ(hn::ln2, hn::ln2_v<double>);
  CHECK_EQ(hn::ln10, hn::ln10_v<double>);
  CHECK_EQ(hn::sqrt2, hn::sqrt2_v<double>);
  CHECK_EQ(hn::sqrt3, hn::sqrt3_v<double>);
  CHECK_EQ(hn::inv_sqrt3, hn::inv_sqrt3_v<double>);
  CHECK_EQ(hn::egamma, hn::egamma_v<double>);
  CHECK_EQ(hn::phi, hn::phi_v<double>);
}

#ifndef HEADSTART_NUMBERS_HPP
#define HEADSTART_NUMBERS_HPP

#include "detail/arithmetic.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The constants of mathematics.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The number of type T that is nearest to the sum of three. The first is the
/// nearest `double`, the second is the nearest one to what is missing, and so
/// is the third: together 159 bits, and a `_Float128` has 113.
template <class T>
constexpr T nearest_constant(double first, double second, double third) {
  static_assert(is_float<remove_cv_t<T>>,
                "only a type of floating-point numbers has these constants");
  return static_cast<T>(first) +
         (static_cast<T>(second) + static_cast<T>(third));
}

} // namespace detail

namespace numbers {

/// The base of the natural logarithm.
template <class T>
inline constexpr T e_v = detail::nearest_constant<T>(
    0x1.5bf0a8b145769p+1, 0x1.4d57ee2b1013ap-53, -0x1.618713a31d3e2p-109);
/// log2(e)
template <class T>
inline constexpr T log2e_v = detail::nearest_constant<T>(
    0x1.71547652b82fep+0, 0x1.777d0ffda0d24p-56, -0x1.60bb8a5442ab9p-110);
/// log10(e)
template <class T>
inline constexpr T log10e_v = detail::nearest_constant<T>(
    0x1.bcb7b1526e50ep-2, 0x1.95355baaafad3p-57, 0x1.ee191f71a3012p-112);
template <class T>
inline constexpr T pi_v = detail::nearest_constant<T>(
    0x1.921fb54442d18p+1, 0x1.1a62633145c07p-53, -0x1.f1976b7ed8fbcp-109);
/// 1 / pi
template <class T>
inline constexpr T inv_pi_v = detail::nearest_constant<T>(
    0x1.45f306dc9c883p-2, -0x1.6b01ec5417056p-56, -0x1.6447e493ad4cep-110);
/// 1 / sqrt(pi)
template <class T>
inline constexpr T inv_sqrtpi_v = detail::nearest_constant<T>(
    0x1.20dd750429b6dp-1, 0x1.1ae3a914fed80p-57, -0x1.3cbbebf65f145p-112);
/// ln(2)
template <class T>
inline constexpr T ln2_v = detail::nearest_constant<T>(
    0x1.62e42fefa39efp-1, 0x1.abc9e3b39803fp-56, 0x1.7b57a079a1934p-111);
/// ln(10)
template <class T>
inline constexpr T ln10_v = detail::nearest_constant<T>(
    0x1.26bb1bbb55516p+1, -0x1.f48ad494ea3e9p-53, -0x1.9ebae3ae0260cp-107);
template <class T>
inline constexpr T sqrt2_v = detail::nearest_constant<T>(
    0x1.6a09e667f3bcdp+0, -0x1.bdd3413b26456p-54, 0x1.57d3e3adec175p-108);
template <class T>
inline constexpr T sqrt3_v = detail::nearest_constant<T>(
    0x1.bb67ae8584caap+0, 0x1.cec95d0b5c1e3p-54, -0x1.f11db689f2ccfp-110);
/// 1 / sqrt(3)
template <class T>
inline constexpr T inv_sqrt3_v = detail::nearest_constant<T>(
    0x1.279a74590331cp-1, 0x1.34863e0792bedp-55, -0x1.a82f9e6c53222p-109);
/// The number of Euler and Mascheroni.
template <class T>
inline constexpr T egamma_v = detail::nearest_constant<T>(
    0x1.2788cfc6fb619p-1, -0x1.6cb90701fbfabp-58, -0x1.34a95e3133c51p-112);
/// The golden ratio.
template <class T>
inline constexpr T phi_v = detail::nearest_constant<T>(
    0x1.9e3779b97f4a8p+0, -0x1.f506319fcfd19p-55, 0x1.b906821044ed8p-109);

inline constexpr double e = e_v<double>;
inline constexpr double log2e = log2e_v<double>;
inline constexpr double log10e = log10e_v<double>;
inline constexpr double pi = pi_v<double>;
inline constexpr double inv_pi = inv_pi_v<double>;
inline constexpr double inv_sqrtpi = inv_sqrtpi_v<double>;
inline constexpr double ln2 = ln2_v<double>;
inline constexpr double ln10 = ln10_v<double>;
inline constexpr double sqrt2 = sqrt2_v<double>;
inline constexpr double sqrt3 = sqrt3_v<double>;
inline constexpr double inv_sqrt3 = inv_sqrt3_v<double>;
inline constexpr double egamma = egamma_v<double>;
inline constexpr double phi = phi_v<double>;

} // namespace numbers
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

#ifndef HEADSTART_DETAIL_POLYNOMIALS_HPP
#define HEADSTART_DETAIL_POLYNOMIALS_HPP

#include "whole_parts.hpp"
#include "wide_functions.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The polynomials of Hermite, for <cmath>.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// H(0, x) is 1, H(1, x) is 2 * x, and each later one is made from two:
/// H(n + 1, x) = 2 * x * H(n, x) - 2 * n * H(n - 1, x).
template <class T> constexpr T find_hermite(unsigned order, T x) noexcept {
  if (detail::is_nan(x) || order == 0) {
    return detail::is_nan(x) ? x : T(1);
  }
  if (!detail::is_finite(x)) {
    return order % 2 == 0 ? detail::absolute(x) : x;
  }
  constexpr int words = words_for<T>;
  const auto twice = detail::widen<words>(x) * 2;
  auto before = wide_one<words>;
  auto result = twice;
  for (unsigned n = 1; n < order; ++n) {
    const auto next = twice * result - before * static_cast<int>(2 * n);
    before = result;
    result = next;
  }
  return detail::nearest<T>(result);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

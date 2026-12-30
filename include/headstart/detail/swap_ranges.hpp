#ifndef HEADSTART_DETAIL_SWAP_RANGES_HPP
#define HEADSTART_DETAIL_SWAP_RANGES_HPP

#include "rotate.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Exchanging two elements, or the elements of two ranges.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Exchanges the elements at two places.
template <class A, class B, class... Never>
constexpr void iter_swap(A a, B b, detail::never<Never>...) {
  detail::swap_places(a, b);
}
/// Exchanges each element of a range with one of another range. Returns the
/// place behind the last one there.
template <class A, class B, class... Never>
constexpr B swap_ranges(A first, A last, B other, detail::never<Never>...) {
  for (; first != last; ++first) {
    detail::swap_places(first, other);
    ++other;
  }
  return other;
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

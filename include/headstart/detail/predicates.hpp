#ifndef HEADSTART_DETAIL_PREDICATES_HPP
#define HEADSTART_DETAIL_PREDICATES_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What an algorithm compares with when its caller doesn't say it.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

struct by_equality {
  template <class T, class U> constexpr bool operator()(T &&a, U &&b) const {
    return detail::truth(a == b);
  }
};
struct by_less {
  template <class T, class U> constexpr bool operator()(T &&a, U &&b) const {
    return detail::truth(a < b);
  }
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

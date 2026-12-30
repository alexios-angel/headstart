#ifndef HEADSTART_DETAIL_IMMORTAL_HPP
#define HEADSTART_DETAIL_IMMORTAL_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Global objects that live as long as the program.

// Before C++20 clang still has each of them ended when the program ends, and
// that takes functions of a C++ library.
#if __has_cpp_attribute(clang::no_destroy)
#define HEADSTART_NEVER_ENDED [[clang::no_destroy]]
#else
#define HEADSTART_NEVER_ENDED
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// An object that nobody ends, so that the destructors of other global objects
/// can still use it.
template <class T> union immortal {
  constexpr immortal() noexcept : value() {}
  HEADSTART_CONSTEXPR20 ~immortal() {}
  T value;
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

#ifndef HEADSTART_DETAIL_IDENTITY_HPP
#define HEADSTART_DETAIL_IDENTITY_HPP

#include "../config.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The function that changes nothing. Every algorithm of std::ranges has it as
/// its projection when it gets no other.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Gives back what it gets.
struct identity {
  using is_transparent = void;
  template <class T>
  [[nodiscard]] constexpr T &&operator()(T &&value) const noexcept {
    return static_cast<T &&>(value);
  }
};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

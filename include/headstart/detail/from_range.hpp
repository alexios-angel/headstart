#ifndef HEADSTART_DETAIL_FROM_RANGE_HPP
#define HEADSTART_DETAIL_FROM_RANGE_HPP

#include "../config.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The tag of constructors that take the elements of a range.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Says to the constructor of a container that a range comes next, whose
/// elements it takes: `vector<int> v(from_range, list);`.
struct from_range_t {
  explicit from_range_t() = default;
};
inline constexpr from_range_t from_range{};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

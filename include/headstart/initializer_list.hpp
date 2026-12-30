#ifndef HEADSTART_INITIALIZER_LIST_HPP
#define HEADSTART_INITIALIZER_LIST_HPP

#include "config.hpp"
#include "detail/initializer_list.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The type of `{1, 2, 3}`. The compiler knows it by name, so it is the one of
/// std.

namespace headstart {
inline namespace HEADSTART_ABI {
using std::initializer_list;

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

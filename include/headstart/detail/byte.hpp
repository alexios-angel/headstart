#ifndef HEADSTART_DETAIL_BYTE_HPP
#define HEADSTART_DETAIL_BYTE_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The type of <cstddef> that other headers need as well.

namespace headstart {
inline namespace HEADSTART_ABI {

/// A piece of memory: neither a number nor a character. As with char, any
/// object can be looked at through it.
#if HEADSTART_MSVC
enum class byte : unsigned char {};
#else
enum class __attribute__((__may_alias__)) byte : unsigned char {};
#endif

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

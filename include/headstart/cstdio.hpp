#ifndef HEADSTART_CSTDIO_HPP
#define HEADSTART_CSTDIO_HPP

#include "detail/c_library.hpp"
#include "detail/size.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Input and output of text, as in <cstdio>. Only puts() is here so far.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Writes a text and a new line to the standard output. Gives a negative number
/// if that fails. It is the function of the C library, so what both write comes
/// out in the right order.
///
/// It isn't constexpr: clang would call it for both texts in
/// `good ? puts("yes") : puts("no")`.
#if HEADSTART_MSVC
HEADSTART_C_FUNCTION int __cdecl puts(const char *text);
#else
int puts(const char *text) HEADSTART_FROM_C(puts);
#endif

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

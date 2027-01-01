#ifndef HEADSTART_DETAIL_FORMAT_OUTPUT_HPP
#define HEADSTART_DETAIL_FORMAT_OUTPUT_HPP

#include "c_library.hpp"
#include "size.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What print() needs of the C library: the standard output, fwrite(), and why
/// that one has failed. As with puts(), what printf() has written before comes
/// out first. Each library has other names for these.

#if HEADSTART_MSVC
struct _iobuf; // The library calls it FILE.
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

#if HEADSTART_MSVC
using c_stream = _iobuf;
// A program may read the library's own headers, too. They say where each of
// these comes from, and it is an error if we don't.
#ifdef _DLL
#define HEADSTART_C_LINKAGE extern "C" __declspec(dllimport)
#else
#define HEADSTART_C_LINKAGE extern "C"
#endif
HEADSTART_C_LINKAGE c_stream *__cdecl __acrt_iob_func(unsigned number);
HEADSTART_C_LINKAGE int *__cdecl _errno();
HEADSTART_C_LINKAGE size_t __cdecl fwrite(const void *from, size_t size,
                                          size_t count, c_stream *to);
#undef HEADSTART_C_LINKAGE
inline int *c_error() { return _errno(); }
inline c_stream *standard_output() { return __acrt_iob_func(1); }
#else
struct c_stream; // The library calls it FILE.
size_t fwrite(const void *from, size_t size, size_t count, c_stream *to)
    HEADSTART_FROM_C(fwrite);
#ifdef _WIN32
int *c_error() HEADSTART_FROM_C(_errno);
c_stream *find_stream(unsigned number) HEADSTART_FROM_C(__acrt_iob_func);
inline c_stream *standard_output() { return detail::find_stream(1); }
#else
#if defined(__APPLE__) || defined(__FreeBSD__)
int *c_error() HEADSTART_FROM_C(__error);
extern void *output_stream HEADSTART_FROM_C(__stdoutp);
#else
int *c_error() HEADSTART_FROM_C(__errno_location);
extern void *output_stream HEADSTART_FROM_C(stdout);
#endif
inline c_stream *standard_output() {
  return static_cast<c_stream *>(output_stream);
}
#endif
#endif

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

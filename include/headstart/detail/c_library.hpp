#ifndef HEADSTART_DETAIL_C_LIBRARY_HPP
#define HEADSTART_DETAIL_C_LIBRARY_HPP

#include "../config.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Some things belong to the C library in the whole program, such as what waits
/// in the buffer of the standard output. For these Headstart calls the function
/// of that library. start.hpp has the same ones for a program without it.

#if HEADSTART_MSVC
/// Stands before our declaration of a function of C. A program may read the
/// header of C after it, which says if the function comes from a DLL, and it is
/// an error if ours doesn't.
#ifdef _DLL
#define HEADSTART_C_FUNCTION extern "C" __declspec(dllimport)
#else
#define HEADSTART_C_FUNCTION extern "C"
#endif
#else
#define HEADSTART_AS_TEXT_2(name) #name
#define HEADSTART_AS_TEXT(name) HEADSTART_AS_TEXT_2(name)
/// The name that a function of C has for the linker. Our declaration of it gets
/// a name of its own, because a program may read the header of C, too.
#define HEADSTART_FROM_C(name)                                                 \
  __asm__(HEADSTART_AS_TEXT(__USER_LABEL_PREFIX__) #name)
#endif

#endif

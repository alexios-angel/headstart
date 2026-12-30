#ifndef HEADSTART_ARCH_ARMV7_START_HPP
#define HEADSTART_ARCH_ARMV7_START_HPP

#include "../detail/start_steps.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Three things that compilers for 32-bit ARM expect of a C library, besides
/// what they expect everywhere. ARM's documents about the run-time ABI and the
/// C++ ABI describe them. This is for a program without such a library.

#if defined(__arm__) && defined(__ELF__)
namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::start {

int add_ending_of(void *, void (*)(void *), void *) __asm__("__aeabi_atexit");
[[noreturn]] void divided_by_zero() __asm__("__aeabi_idiv0");
[[noreturn]] void wide_divided_by_zero() __asm__("__aeabi_ldiv0");

/// As __cxa_atexit(), but the first two arguments have changed places.
HEADSTART_KEPT int add_ending_of(void *with, void (*run)(void *), void *) {
  return at_the_end.add({run, with}) ? 0 : -1;
}
// The functions that divide are in libgcc, and call these.
[[noreturn]] HEADSTART_KEPT void divided_by_zero() {
  HEADSTART_ABORT("a number was divided by 0");
}
[[noreturn]] HEADSTART_KEPT void wide_divided_by_zero() {
  start::divided_by_zero();
}

} // namespace detail::start
} // namespace HEADSTART_ABI
} // namespace headstart

// Where the pointer of a thread is. It may change no register but r0.
__asm__(".pushsection .text\n.globl __aeabi_read_tp\n"
        ".type __aeabi_read_tp, STT_FUNC\n__aeabi_read_tp:\n"
        " mrc p15, 0, r0, c13, c0, 3\n bx lr\n.popsection\n");
#endif

#endif

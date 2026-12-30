#ifndef HEADSTART_START_HPP
#define HEADSTART_START_HPP

#include "arch/arm64_atomics.hpp"
#include "detail/start_blocks.hpp"
#include "detail/start_steps.hpp"
#include "system/linux_start.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// For a program without a C library: where it begins, and what compilers
/// expect such a library to have. One file of the program includes this, and
/// it is linked with `-nostdlib -static`. No other header includes it.

/// One of each is enough for a program. If a compiler puts one into its caller,
/// it also warns about ways through it that are never taken there.
#define HEADSTART_ONCE HEADSTART_KEPT __attribute__((__noinline__))

extern "C" {
HEADSTART_ONCE void *memcpy(void *to, const void *from,
                            headstart::size_t size) noexcept {
  headstart::detail::start::copy(static_cast<char *>(to),
                                 static_cast<const char *>(from), size);
  return to;
}
HEADSTART_ONCE void *memmove(void *to, const void *from,
                             headstart::size_t size) noexcept {
  return memcpy(to, from, size);
}
HEADSTART_ONCE void *memset(void *to, int value,
                            headstart::size_t size) noexcept {
  headstart::detail::start::fill(static_cast<char *>(to),
                                 static_cast<unsigned char>(value), size);
  return to;
}
HEADSTART_ONCE int memcmp(const void *a, const void *b,
                          headstart::size_t size) noexcept {
  return headstart::detail::start::compare(static_cast<const char *>(a),
                                           static_cast<const char *>(b), size);
}
// Without -ffreestanding compilers make calls of these two, too.
HEADSTART_ONCE int bcmp(const void *a, const void *b,
                        headstart::size_t size) noexcept {
  return memcmp(a, b, size);
}
HEADSTART_ONCE headstart::size_t strlen(const char *text) noexcept {
  return headstart::detail::start::length(text);
}

/// Has a function called at the end of the program, the last one first.
HEADSTART_KEPT int atexit(void (*run)()) noexcept {
  const auto call = [](void *with) { reinterpret_cast<void (*)()>(with)(); };
  return headstart::detail::start::at_the_end.add(
             {call, reinterpret_cast<void *>(run)})
             ? 0
             : -1;
}
[[noreturn]] HEADSTART_KEPT void abort() noexcept { HEADSTART_ABORT("abort"); }
}

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::start {

// The names that compilers have for what follows. The first one is called for
// each variable with a destructor.
int add_ending(void (*)(void *), void *, void *) __asm__("__cxa_atexit");
HEADSTART_KEPT void *this_program __asm__("__dso_handle");
// <cstring> has two functions with this name.
const void *find_byte(const void *, int, size_t) __asm__("memchr");
[[noreturn]] void broken_stack() __asm__("__stack_chk_fail");
[[noreturn]] void function_without_body() __asm__("__cxa_pure_virtual");
int count_ones(unsigned long long bits) __asm__("__popcountdi2");

HEADSTART_KEPT int add_ending(void (*run)(void *), void *with, void *) {
  return at_the_end.add({run, with}) ? 0 : -1;
}
HEADSTART_ONCE const void *find_byte(const void *from, int value, size_t size) {
  return start::find(static_cast<const char *>(from),
                     static_cast<unsigned char>(value), size);
}
[[noreturn]] HEADSTART_KEPT void broken_stack() {
  HEADSTART_ABORT("something wrote behind an array on the stack");
}
[[noreturn]] HEADSTART_KEPT void function_without_body() {
  HEADSTART_ABORT("a function without a body was called");
}
HEADSTART_KEPT int count_ones(unsigned long long bits) {
  int ones = 0;
  for (; bits != 0; bits &= bits - 1) {
    ++ones;
  }
  return ones;
}

} // namespace detail::start
} // namespace HEADSTART_ABI
} // namespace headstart
#undef HEADSTART_ONCE
#undef HEADSTART_KEPT

#endif

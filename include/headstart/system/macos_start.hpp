#ifndef HEADSTART_SYSTEM_MACOS_START_HPP
#define HEADSTART_SYSTEM_MACOS_START_HPP

#include "../detail/target.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// A program for macOS begins in libSystem, so there is little to do for one
/// that is linked with nothing else.
///
/// Who has Apple's SDK would need only the first function. Who links for macOS
/// on another system writes the list of what is in libSystem by hand, from the
/// names that a program asks for. The rest is there for them: it keeps this
/// list short, and names what linkers want to find on it.

#ifdef __APPLE__
#include "../detail/start_steps.hpp"

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::start {

int random_bytes(void *to, size_t size) HEADSTART_FROM_C(getentropy);
/// The number that guards the stack, another one in each run. libSystem has one
/// as well.
HEADSTART_KEPT size_t stack_guard HEADSTART_FROM_C(__stack_chk_guard);
__attribute__((__constructor__(101),
               __no_stack_protector__)) HEADSTART_KEPT void
make_guard() {
  start::random_bytes(&stack_guard, sizeof(stack_guard));
  stack_guard &= ~size_t{0xff}; // A text that goes too far ends at this 0.
}

/// Linkers look for it in libSystem if a program is for macOS 11 or older, but
/// nothing in the program would ask for it.
extern const char lazy_calls __asm__("dyld_stub_binder");
HEADSTART_KEPT const char *const needs_lazy_calls = &lazy_calls;

} // namespace detail::start
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

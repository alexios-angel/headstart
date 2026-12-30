#ifndef HEADSTART_SYSTEM_LINUX_START_HPP
#define HEADSTART_SYSTEM_LINUX_START_HPP

#include "../detail/target.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Where a program without a C library begins on Linux. The ABI of the
/// processor says what is on its stack then, and getauxval(3) which facts are
/// among it.

#if defined(__linux__) && defined(HEADSTART_ENTRY)
#include "../detail/start_steps.hpp"
#include "../detail/start_threads.hpp"

extern "C" {
// For programs that ask for it.
HEADSTART_KEPT char **environ;
}

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::system {

HEADSTART_KEPT int read_clock(int clock, long long *to) {
  return static_cast<int>(system::call(calls.clock_gettime, clock, to));
}
// Without this, its section would be the one where GCC puts destructors.
[[noreturn]]
__attribute__((__section__(".text.headstart_exit"))) HEADSTART_KEPT void
end_program(int status) {
  start::at_the_end.run();
  start::run_destructors(start::destructors, start::destructors_end);
  system::call(calls.exit_group, status);
  HEADSTART_ABORT("the program has ended");
}

} // namespace detail::system

namespace detail::start {

// main() by all of its names: with -ffreestanding clang gives it one like that
// of any other function.
using main_function = int(int, char **, char **);
#define HEADSTART_MAIN(name, symbol)                                           \
  __attribute__((__weak__)) main_function name __asm__(symbol)
HEADSTART_MAIN(main_c, "main");
HEADSTART_MAIN(main_0, "_Z4mainv");
HEADSTART_MAIN(main_2, "_Z4mainiPPc");
HEADSTART_MAIN(main_2_const, "_Z4mainiPPKc");
HEADSTART_MAIN(main_3, "_Z4mainiPPcS0_");
#undef HEADSTART_MAIN

/// The number that guards the stack. Some processors have it beside the
/// thread-local variables, and compilers look for it there.
HEADSTART_KEPT size_t stack_guard __asm__("__stack_chk_guard");

/// What Linux says about the program, each fact at its number.
using program_facts = const char *[26];

/// Makes the thread-local variables of the first thread.
inline void begin_threads(const program_facts &facts) {
  if (facts[3] != nullptr) {
    thread_variables.find(facts[3], reinterpret_cast<size_t>(facts[4]),
                          reinterpret_cast<size_t>(facts[5]));
  }
  void *const memory = system::get_pages(thread_variables.size());
  if (memory == nullptr) {
    HEADSTART_ABORT("no memory for the thread-local variables");
  }
  arch::set_thread_pointer(thread_variables.make(memory, stack_guard));
}
[[noreturn]] inline void run_program(int count, char **arguments) {
  start::run_constructors(first_steps, first_steps_end, count, arguments,
                          environ);
  start::run_constructors(constructors, constructors_end, count, arguments,
                          environ);
  main_function *const names[] = {main_c, main_0, main_2, main_2_const, main_3};
  for (main_function *const program : names) {
    if (program != nullptr) {
      system::end_program(program(count, arguments, environ));
    }
  }
  HEADSTART_ABORT("a program without main()");
}

/// The first function. Until there are thread-local variables, the compiler
/// must not guard its stack, and it calls no other function. That is why both
/// arrays are static: to fill one with zeros is a call.
[[noreturn]] void begin(long *stack) __asm__("headstart_begin");
#if HEADSTART_GCC == 10
__attribute__((__optimize__("no-stack-protector")))
#else
__attribute__((__no_stack_protector__))
#endif
HEADSTART_KEPT void begin(long *stack) {
  static size_t first_area[8];
  static program_facts facts;
  auto **arguments = reinterpret_cast<char **>(stack + 1);
  environ = arguments + *stack + 1;
  const char *const *end = environ;
  while (*end != nullptr) {
    ++end;
  }
  for (const char *const *fact = end + 1; *fact != nullptr; fact += 2) {
    const auto number = reinterpret_cast<size_t>(*fact);
    if (number < 26) {
      facts[number] = fact[1];
    }
  }
  if (facts[7] == nullptr) { // There is no loader, which would have done this.
    if (facts[25] != nullptr) {
      stack_guard = *reinterpret_cast<const size_t *>(facts[25]);
    }
    first_area[2 + guard_place] = stack_guard;
    arch::set_thread_pointer(first_area + 2);
    start::begin_threads(facts);
  }
  start::run_program(static_cast<int>(*stack), arguments);
}

} // namespace detail::start
} // namespace HEADSTART_ABI
} // namespace headstart

__asm__(".pushsection .text\n.globl _start\n.type _start, STT_FUNC\n"
        "_start:\n" HEADSTART_ENTRY(headstart_begin) "\n.popsection\n");
#endif

#endif

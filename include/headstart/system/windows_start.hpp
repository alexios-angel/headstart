#ifndef HEADSTART_SYSTEM_WINDOWS_START_HPP
#define HEADSTART_SYSTEM_WINDOWS_START_HPP

#include "../detail/target.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Where a program without a C library begins on Windows, for x86-64 and arm64.
/// Compilers and linkers have names for what such a library has to have, which
/// Microsoft's "CRT initialization" and "x64 prolog and epilog" describe.

#ifdef _WIN64
#include "../detail/start_arguments.hpp"
#include "../detail/start_steps.hpp"
#include "windows_threads.hpp"
#include "windows_variables.hpp"

extern "C" {
/// Compilers want to find it in a program that has numbers with a point.
HEADSTART_KEPT int _fltused = 0x9875;
}

// The linker sorts the parts of the section .CRT by the letters behind the $.
// Compilers put constructors between XCA and XCZ, and what is to be done at the
// end between XPA and XTZ. Between two of them there may be zeros.
__asm__(".section .CRT$XCA,\"dr\"\n"
        ".globl headstart_constructors\nheadstart_constructors: .quad 0\n"
        ".section .CRT$XCZ,\"dr\"\n"
        ".globl headstart_constructors_end\nheadstart_constructors_end: .quad "
        "0\n"
        ".section .CRT$XPA,\"dr\"\n"
        ".globl headstart_endings\nheadstart_endings: .quad 0\n"
        ".section .CRT$XTZ,\"dr\"\n"
        ".globl headstart_endings_end\nheadstart_endings_end: .quad 0\n"
        ".text\n");

// A function with more than a page on its stack calls this one first. Windows
// only makes the stack larger when somebody uses its next page, so this reads
// from each of them.
#ifdef __x86_64__
__asm__(".globl __chkstk\n__chkstk:\n lea 8(%rsp), %r10\n mov %rax, %r11\n"
        "1: cmp $4096, %r11\n jb 2f\n sub $4096, %r10\n test %r10, (%r10)\n"
        " sub $4096, %r11\n jmp 1b\n"
        "2: sub %r11, %r10\n test %r10, (%r10)\n ret\n");
#else
__asm__(".globl __chkstk\n.p2align 2\n__chkstk:\n lsl x16, x15, #4\n"
        " mov x17, sp\n1: sub x17, x17, #4096\n ldr xzr, [x17]\n"
        " subs x16, x16, #4096\n b.gt 1b\n ret\n");
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::start {

extern const constructor constructors[] __asm__("headstart_constructors");
extern const constructor
    constructors_end[] __asm__("headstart_constructors_end");
extern const constructor endings[] __asm__("headstart_endings");
extern const constructor endings_end[] __asm__("headstart_endings_end");

} // namespace detail::start

namespace detail::system {

void end_process(unsigned status) HEADSTART_FROM_C(ExitProcess);
[[noreturn]] HEADSTART_KEPT void end_program(int status) {
  start::end_variables();
  start::at_the_end.run();
  start::run_destructors(start::endings, start::endings_end);
  system::end_process(static_cast<unsigned>(status));
  HEADSTART_ABORT("the program has ended");
}

} // namespace detail::system

namespace detail::threads {

size_t create_thread(void *rules, size_t stack, void *(*run)(void *),
                     void *with, unsigned how, unsigned *number)
    HEADSTART_FROM_C(CreateThread);
/// There is no C library that would have to know the thread.
HEADSTART_KEPT size_t begin_thread(void *rules, unsigned stack,
                                   void *(*run)(void *), void *with,
                                   unsigned how, unsigned *number) {
  return threads::create_thread(rules, stack, run, with, how, number);
}

} // namespace detail::threads

namespace detail::start {

// main() by all of its names: with -ffreestanding clang gives it one like that
// of any other function.
using main_function = int(int, char **, char **);
#define HEADSTART_MAIN(name, symbol)                                           \
  __attribute__((__weak__)) main_function name __asm__(symbol)
HEADSTART_MAIN(main_c, "main");
HEADSTART_MAIN(main_0, "?main@@YAHXZ");
HEADSTART_MAIN(main_2, "?main@@YAHHPEAPEAD@Z");
HEADSTART_MAIN(main_2_const, "?main@@YAHHPEAPEBD@Z");
#undef HEADSTART_MAIN

system::wide_path all_arguments() HEADSTART_FROM_C(GetCommandLineW);
/// The first function.
[[noreturn]] void begin() __asm__("mainCRTStartup");
HEADSTART_KEPT void begin() {
  // An argument has at least one character and a gap behind it, so half as many
  // as there are characters is the most. 65001 is the number of UTF-8.
  const system::wide_path line = start::all_arguments();
  const int size =
      system::to_narrow(65001, 0, line, -1, nullptr, 0, nullptr, nullptr);
  const size_t most = (static_cast<size_t>(size) / 2) + 2;
  auto **const arguments = static_cast<char **>(
      system::get_pages((most * sizeof(char *)) + static_cast<size_t>(size)));
  if (arguments == nullptr) {
    HEADSTART_ABORT("no memory for the arguments");
  }
  char *const text = reinterpret_cast<char *>(arguments + most);
  system::to_narrow(65001, 0, line, -1, text, size, nullptr, nullptr);
  const int count = start::split_arguments(text, arguments);
  char *none[] = {nullptr};
  start::make_variables();
  start::run_constructors(constructors, constructors_end, count, arguments,
                          none);
  main_function *const names[] = {main_c, main_0, main_2, main_2_const};
  for (main_function *const program : names) {
    if (program != nullptr) {
      system::end_program(program(count, arguments, none));
    }
  }
  HEADSTART_ABORT("a program without main()");
}

} // namespace detail::start
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

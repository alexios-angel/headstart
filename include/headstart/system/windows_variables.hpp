#ifndef HEADSTART_SYSTEM_WINDOWS_VARIABLES_HPP
#define HEADSTART_SYSTEM_WINDOWS_VARIABLES_HPP

#include "../detail/construct.hpp"
#include "../detail/start_steps.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Thread-local variables, and variables in functions, for a program without a
/// C library on Windows. Clang calls these functions as Microsoft's compiler
/// does, and says in MicrosoftCXXABI.cpp what it expects of them. "PE Format"
/// describes the directory with which Windows makes the variables.

#ifdef _WIN64
extern "C" {
HEADSTART_KEPT unsigned long _tls_index = 0; // Windows says which one we are.
HEADSTART_KEPT thread_local bool __tls_guard = false;
HEADSTART_KEPT thread_local int _Init_thread_epoch = -0x7fffffff - 1;
}

// The linker sorts the parts of a section by the letters behind the $. The
// variables are in .tls$, and what makes them is between XDA and XDZ. Windows
// calls the functions from XLA on until there is a zero.
__asm__(".section .tls,\"dw\"\nheadstart_variables: .quad 0\n"
        ".section .tls$ZZZ,\"dw\"\nheadstart_variables_end: .quad 0\n"
        ".section .CRT$XDA,\"dr\"\n"
        ".globl headstart_makers\nheadstart_makers: .quad 0\n"
        ".section .CRT$XDZ,\"dr\"\n"
        ".globl headstart_makers_end\nheadstart_makers_end: .quad 0\n"
        ".section .CRT$XLA,\"dr\"\nheadstart_calls: .quad __dyn_tls_init\n"
        ".section .CRT$XLZ,\"dr\"\n.quad 0\n"
        ".section .rdata,\"dr\"\n.p2align 3\n.globl _tls_used\n_tls_used:\n"
        " .quad headstart_variables, headstart_variables_end\n"
        " .quad _tls_index, headstart_calls\n .long 0, 0\n.text\n");

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::start {

extern const constructor makers[] __asm__("headstart_makers");
extern const constructor makers_end[] __asm__("headstart_makers_end");

void make_variables() __asm__("__dyn_tls_on_demand_init");
void change_thread(void *, unsigned long, void *) __asm__("__dyn_tls_init");
int add_variable(void (*)()) __asm__("__tlregdtor");
void begin_variable(int *) __asm__("_Init_thread_header");
void end_variable(int *) __asm__("_Init_thread_footer");

/// What this thread does at its end. Few threads have such a variable, so there
/// is only memory for it when the first one asks.
inline thread_local ending *ends_of_variables = nullptr;

/// Makes those of this thread, unless it has them already.
HEADSTART_KEPT void make_variables() {
  if (!__tls_guard) {
    __tls_guard = true;
    start::run_constructors(makers, makers_end, 0, nullptr, nullptr);
  }
}
inline void end_variables() {
  ending *const all = ends_of_variables;
  if (all != nullptr) {
    all->run();
    ends_of_variables = nullptr;
    system::give_pages_back(all, sizeof(ending));
  }
}
/// Windows calls it in each thread but the first, when that begins (2) and when
/// it ends (3).
HEADSTART_KEPT void change_thread(void *, unsigned long why, void *) {
  if (why == 2) {
    start::make_variables();
  } else if (why == 3) {
    start::end_variables();
  }
}
/// Compilers call it for each thread-local variable with a destructor.
HEADSTART_KEPT int add_variable(void (*end)()) {
  if (ends_of_variables == nullptr) {
    void *const memory = system::get_pages(sizeof(ending));
    if (memory == nullptr) {
      return -1;
    }
    ends_of_variables = detail::make(static_cast<ending *>(memory));
  }
  const auto call = [](void *with) { reinterpret_cast<void (*)()>(with)(); };
  return ends_of_variables->add({call, reinterpret_cast<void *>(end)}) ? 0 : -1;
}

/// A variable in a function has a number beside it: 0 until somebody makes it,
/// -1 meanwhile, and then one more than the last one that was made, from the
/// smallest number on. Compilers don't call this if a thread knows of at least
/// so many already.
inline int newest_variable = -0x7fffffff - 1;

/// Leaves -1 there if this thread has to make it. All others wait.
HEADSTART_KEPT void begin_variable(int *one) {
  int now = 0;
  while (!__atomic_compare_exchange_n(one, &now, -1, false, __ATOMIC_ACQUIRE,
                                      __ATOMIC_ACQUIRE)) {
    if (now != -1) {
      _Init_thread_epoch = __atomic_load_n(&newest_variable, __ATOMIC_ACQUIRE);
      return;
    }
    system::give_way();
    now = 0;
  }
}
HEADSTART_KEPT void end_variable(int *one) {
  const int number = __atomic_add_fetch(&newest_variable, 1, __ATOMIC_ACQ_REL);
  __atomic_store_n(one, number, __ATOMIC_RELEASE);
}

} // namespace detail::start
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

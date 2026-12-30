#ifndef HEADSTART_ARCH_RISCV64_HPP
#define HEADSTART_ARCH_RISCV64_HPP

#include "../detail/linux_calls.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// 64-bit RISC-V: <asm-generic/unistd.h>, syscall(2), and its ABI for ELF.

#if defined(__riscv) && __riscv_xlen == 64
namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::arch {

inline constexpr linux_calls calls = {
    63,  64,  56,  57, 62,  // read write openat close lseek
    291, 61,  34,  35, 276, // statx getdents64 mkdirat unlinkat renameat2
    222, 226, 215,          // mmap mprotect munmap
    113, 115, 278,          // clock_gettime clock_nanosleep getrandom
    98,  220, 93,  94,      // futex clone exit exit_group
    124, 123, 0,            // sched_yield sched_getaffinity large_files
};

inline long system_call(long number, const long (&with)[6]) noexcept {
  register const long a7 __asm__("a7") = number;
  register long a0 __asm__("a0") = with[0];
  register const long a1 __asm__("a1") = with[1];
  register const long a2 __asm__("a2") = with[2];
  register const long a3 __asm__("a3") = with[3];
  register const long a4 __asm__("a4") = with[4];
  register const long a5 __asm__("a5") = with[5];
  __asm__ volatile("ecall"
                   : "+r"(a0)
                   : "r"(a7), "r"(a1), "r"(a2), "r"(a3), "r"(a4), "r"(a5)
                   : "memory");
  return a0;
}
// This is `pause`. Without it a processor sees a barrier that does nothing.
inline void relax() noexcept { __asm__ volatile(".4byte 0x100000f"); }

inline constexpr int thread_gap = 0;
inline void set_thread_pointer(const void *place) noexcept {
  __asm__ volatile("mv tp, %0" : : "r"(place));
}
// Linkers make code shorter that finds variables from the register gp.
#define HEADSTART_ENTRY(function)                                              \
  ".option push\n.option norelax\n lla gp, __global_pointer$\n.option pop\n"   \
  " li s0, 0\n li ra, 0\n mv a0, sp\n tail " #function
#define HEADSTART_CLONE "mv a7,a2\n ecall\n beqz a0,1f\n ret\n1:"

} // namespace detail::arch
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

#ifndef HEADSTART_ARCH_ARM64_HPP
#define HEADSTART_ARCH_ARM64_HPP

#include "../detail/linux_calls.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// 64-bit ARM: <asm-generic/unistd.h> and syscall(2).

#ifdef __aarch64__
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
  register const long x8 __asm__("x8") = number;
  register long x0 __asm__("x0") = with[0];
  register const long x1 __asm__("x1") = with[1];
  register const long x2 __asm__("x2") = with[2];
  register const long x3 __asm__("x3") = with[3];
  register const long x4 __asm__("x4") = with[4];
  register const long x5 __asm__("x5") = with[5];
  __asm__ volatile("svc #0"
                   : "+r"(x0)
                   : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4), "r"(x5)
                   : "cc", "memory");
  return x0;
}
// `yield`, which is meant for this, is over at once on most processors.
inline void relax() noexcept { __asm__ volatile("isb"); }

inline constexpr int thread_gap = 16;
inline void set_thread_pointer(const void *place) noexcept {
  __asm__ volatile("msr tpidr_el0, %0" : : "r"(place));
}
#define HEADSTART_ENTRY(function)                                              \
  "mov x29, #0\n mov x30, #0\n mov x0, sp\n b " #function
#define HEADSTART_CLONE "mov x8,x2\n svc #0\n cbz x0,1f\n ret\n1:"

} // namespace detail::arch
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

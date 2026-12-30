#ifndef HEADSTART_ARCH_X86_64_HPP
#define HEADSTART_ARCH_X86_64_HPP

#include "../detail/linux_calls.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// x86-64: <asm/unistd_64.h>, syscall(2), and the ABI of System V.

#ifdef __x86_64__
namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::arch {

inline constexpr linux_calls calls = {
    0,   1,   257, 3,   8,   // read write openat close lseek
    332, 217, 258, 263, 316, // statx getdents64 mkdirat unlinkat renameat2
    9,   10,  11,            // mmap mprotect munmap
    228, 230, 318,           // clock_gettime clock_nanosleep getrandom
    202, 56,  60,  231,      // futex clone exit exit_group
    24,  204, 0,             // sched_yield sched_getaffinity large_files
};

__attribute__((__always_inline__)) inline long
system_call(long number, const long (&with)[6]) noexcept {
  register const long r10 __asm__("r10") = with[3];
  register const long r8 __asm__("r8") = with[4];
  register const long r9 __asm__("r9") = with[5];
  __asm__ volatile("syscall"
                   : "+a"(number)
                   : "D"(with[0]), "S"(with[1]), "d"(with[2]), "r"(r10),
                     "r"(r8), "r"(r9)
                   : "rcx", "r11", "cc", "memory");
  return number;
}
inline void relax() noexcept { __asm__ volatile("pause"); }

inline constexpr int thread_gap = -1; // Thread-local variables are below.
/// It is always inline: a function would look for the guard of its stack, which
/// isn't there yet.
__attribute__((__always_inline__)) inline void
set_thread_pointer(const void *place) noexcept {
  arch::system_call(
      158, {0x1002, static_cast<long>(reinterpret_cast<size_t>(place))});
}
#define HEADSTART_ENTRY(function)                                              \
  "xor %ebp, %ebp\n mov %rsp, %rdi\n and $-16, %rsp\n call " #function
#define HEADSTART_CLONE                                                        \
  "mov %rdx,%rax\n mov %rcx,%r10\n syscall\n test %eax,%eax\n jz 1f\n ret\n1:"

} // namespace detail::arch
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

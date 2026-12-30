#ifndef HEADSTART_ARCH_S390X_HPP
#define HEADSTART_ARCH_S390X_HPP

#include "../detail/linux_calls.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// IBM Z: <asm/unistd_64.h>, syscall(2), and its ABI for ELF.

#ifdef __s390x__
namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::arch {

inline constexpr linux_calls calls = {
    3,   4,   288, 6,   19,  // read write openat close lseek
    379, 220, 289, 294, 347, // statx getdents64 mkdirat unlinkat renameat2
    90,  125, 91,            // mmap mprotect munmap
    260, 262, 349,           // clock_gettime clock_nanosleep getrandom
    238, 120, 1,   248,      // futex clone exit exit_group
    158, 240, 0,             // sched_yield sched_getaffinity large_files
};

/// mmap() wants the address of its arguments instead of them.
inline long system_call(long number, const long (&with)[6]) noexcept {
  register const long r1 __asm__("r1") = number;
  register long r2 __asm__("r2") =
      number == calls.mmap ? reinterpret_cast<long>(&with) : with[0];
  register const long r3 __asm__("r3") = with[1];
  register const long r4 __asm__("r4") = with[2];
  register const long r5 __asm__("r5") = with[3];
  register const long r6 __asm__("r6") = with[4];
  register const long r7 __asm__("r7") = with[5];
  __asm__ volatile("svc 0"
                   : "+r"(r2)
                   : "r"(r1), "r"(r3), "r"(r4), "r"(r5), "r"(r6), "r"(r7)
                   : "cc", "memory");
  return r2;
}
inline void relax() noexcept { __asm__ volatile(""); }
inline constexpr int thread_gap = -1; // Thread-local variables are below.
/// Two access registers have its halves. Always inline, as for x86-64.
__attribute__((__always_inline__)) inline void
set_thread_pointer(const void *place) noexcept {
  __asm__ volatile("sar %%a1,%0\nsrlg %0,%0,32\nsar %%a0,%0" : "+d"(place));
}
#define HEADSTART_ENTRY(function)                                              \
  "lgr %r2,%r15\naghi %r15,-160\nxc 0(8,%r15),0(%r15)\nbrasl %r14," #function
#define HEADSTART_CLONE                                                        \
  "lgr %r1,%r2\nlgr %r2,%r3\nlgr %r3,%r1\nsvc 120\nltgr %r2,%r2\nbnzr %r14\n"

} // namespace detail::arch
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

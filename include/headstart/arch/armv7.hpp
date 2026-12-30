#ifndef HEADSTART_ARCH_ARMV7_HPP
#define HEADSTART_ARCH_ARMV7_HPP

#include "../detail/linux_calls.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// 32-bit ARM since version 7, also as Thumb: <asm/unistd-eabi.h>, syscall(2).

#if defined(__arm__) && __ARM_ARCH >= 7
namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::arch {

inline constexpr linux_calls calls = {
    3,   4,   322,     6,   140, // read write openat close _llseek
    397, 217, 323,     328, 382, // statx getdents64 mkdirat unlinkat renameat2
    192, 125, 91,                // mmap2 mprotect munmap
    403, 384,                    // clock_gettime64 getrandom
    422, 120, 1,       248,      // futex_time64 clone exit exit_group
    158, 242, 0x20000,           // sched_yield sched_getaffinity large_files
};

/// The number belongs into r7, where a function in Thumb has its frame.
HEADSTART_ALWAYS_INLINE long system_call(long number,
                                         const long (&with)[6]) noexcept {
  register const long r12 __asm__("r12") = number;
  register long r0 __asm__("r0") = with[0];
  register const long r1 __asm__("r1") = with[1];
  register const long r2 __asm__("r2") = with[2];
  register const long r3 __asm__("r3") = with[3];
  register const long r4 __asm__("r4") = with[4];
  register const long r5 __asm__("r5") = with[5];
  __asm__ volatile("mov r6, r7\n mov r7, r12\n svc #0\n mov r7, r6"
                   : "+r"(r0)
                   : "r"(r12), "r"(r1), "r"(r2), "r"(r3), "r"(r4), "r"(r5)
                   : "r6", "cc", "memory");
  return r0;
}
inline void relax() noexcept { __asm__ volatile("yield"); }

inline constexpr int thread_gap = 8;
HEADSTART_ALWAYS_INLINE void set_thread_pointer(const void *place) noexcept {
  arch::system_call(0xf0005, {reinterpret_cast<long>(place)});
}
#define HEADSTART_ENTRY(function)                                              \
  "mov r0, sp\n bic r1, r0, #7\n mov sp, r1\n mov r11, #0\n bl " #function
#define HEADSTART_CLONE                                                        \
  "push {r4}\n mov r12, r7\n mov r7, r2\n mov r4, r3\n svc #0\n cmp r0, #0\n"  \
  " beq 1f\n mov r7, r12\n pop {r4}\n bx lr\n1:"

} // namespace detail::arch
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

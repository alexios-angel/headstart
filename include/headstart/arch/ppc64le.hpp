#ifndef HEADSTART_ARCH_PPC64LE_HPP
#define HEADSTART_ARCH_PPC64LE_HPP

#include "../detail/linux_calls.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// 64-bit PowerPC: <asm/unistd_64.h>, Linux's syscall64-abi, and ELFv2.

#if defined(__powerpc64__) && _CALL_ELF == 2
namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::arch {

inline constexpr linux_calls calls = {
    3,   4,   286, 6,   19,  // read write openat close lseek
    383, 202, 287, 292, 357, // statx getdents64 mkdirat unlinkat renameat2
    90,  125, 91,            // mmap mprotect munmap
    246, 248, 359,           // clock_gettime clock_nanosleep getrandom
    221, 120, 1,   234,      // futex clone exit exit_group
    158, 223, 0,             // sched_yield sched_getaffinity large_files
};

/// If one bit of cr0 is set, the answer is the positive number of an error.
inline long system_call(long number, const long (&with)[6]) noexcept {
  register long r0 __asm__("r0") = number;
  register long r3 __asm__("r3") = with[0];
  register long r4 __asm__("r4") = with[1];
  register long r5 __asm__("r5") = with[2];
  register long r6 __asm__("r6") = with[3];
  register long r7 __asm__("r7") = with[4];
  register long r8 __asm__("r8") = with[5];
  __asm__ volatile("sc\n bns+ 1f\n neg 3, 3\n1:"
                   : "+r"(r0), "+r"(r3), "+r"(r4), "+r"(r5), "+r"(r6), "+r"(r7),
                     "+r"(r8)
                   :
                   : "r9", "r10", "r11", "r12", "cr0", "ctr", "xer", "memory");
  return r3;
}
inline void relax() noexcept { __asm__ volatile("or 27, 27, 27"); } // yield

inline constexpr int thread_gap = 0; // The pointer is 0x7000 bytes behind.
inline void set_thread_pointer(const void *place) noexcept {
  __asm__ volatile("addi 13, %0, 0x7000" : : "b"(place));
}
// Functions find their data from r2, so this looks for its own place first.
#define HEADSTART_ENTRY(function)                                              \
  " bcl 20,31,1f\n1: mflr 2\n addis 2,2,.TOC.-1b@ha\n addi 2,2,.TOC.-1b@l\n"   \
  " mr 3,1\n li 0,0\n stdu 0,-32(1)\n mtlr 0\n b " #function
#define HEADSTART_CLONE "mr 0,5\nsc\nbns 1f\nneg 3,3\n1: cmpdi 3,0\nbnelr\n"

} // namespace detail::arch
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

#ifndef HEADSTART_ARCH_I386_HPP
#define HEADSTART_ARCH_I386_HPP

#include "../detail/linux_calls.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// x86 with 32 bits: <asm/unistd_32.h>, syscall(2) and set_thread_area(2).

#ifdef __i386__
namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::arch {

inline constexpr linux_calls calls = {
    3,   4,   295,    6,   140, // read write openat close _llseek
    383, 220, 296,    301, 353, // statx getdents64 mkdirat unlinkat renameat2
    90,  125, 91,               // mmap mprotect munmap
    403, 355,                   // clock_gettime64 getrandom
    422, 120, 1,      252,      // futex_time64 clone exit exit_group
    158, 242, 0x8000,           // sched_yield sched_getaffinity large_files
};

/// mmap() wants the address of its arguments, and no other call has a sixth.
HEADSTART_ALWAYS_INLINE long system_call(long number,
                                         const long (&with)[6]) noexcept {
  __asm__ volatile(
      "int $0x80"
      : "+a"(number)
      : "b"(number == 90 ? reinterpret_cast<long>(&with) : with[0]),
        "c"(with[1]), "d"(with[2]), "S"(with[3]), "D"(with[4])
      : "cc", "memory");
  return number;
}
inline void relax() noexcept { __asm__ volatile("pause"); }
inline constexpr int thread_gap = -1; // Thread-local variables are below.
/// `gs` chooses one of three descriptors: 8 times its number, and 3. A thread
/// begins with that of its parent, a program with none. None is below 6.
HEADSTART_ALWAYS_INLINE void set_thread_pointer(const void *place) noexcept {
  long area[] = {0, reinterpret_cast<long>(place), 0xfffff, 0x51};
  __asm__ volatile("mov %%gs, %0\n shr $3, %0" : "=r"(area[0]));
  area[0] = area[0] < 6 ? -1 : area[0]; // For -1 Linux chooses one.
  arch::system_call(243, {reinterpret_cast<long>(area)});
  __asm__ volatile("mov %0, %%gs" : : "r"((area[0] * 8) + 3));
}
#define HEADSTART_ENTRY(function)                                              \
  "xor %ebp,%ebp\n mov %esp,%eax\n sub $12,%esp\n push %eax\n call " #function
#define HEADSTART_CLONE                                                        \
  "push %ebx\n push %edi\n mov 12(%esp),%ebx\n mov 16(%esp),%ecx\n"            \
  " mov 20(%esp),%eax\n mov 24(%esp),%edi\n int $0x80\n test %eax,%eax\n"      \
  " jz 1f\n pop %edi\n pop %ebx\n ret\n1:"
} // namespace detail::arch
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

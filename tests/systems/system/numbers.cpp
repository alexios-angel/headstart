// The numbers and structures in arch/ are those of the kernel's own headers.
#include "check.hpp"

#include <headstart/detail/target.hpp>

#if defined(__linux__) && defined(HEADSTART_ENTRY)
#include <cerrno>
#include <cstddef>
#include <fcntl.h>
#include <linux/futex.h>
#include <linux/stat.h>
#include <sys/syscall.h>
#ifdef __x86_64__
#include <asm/prctl.h>
#endif

// A processor with 32 bits has these names for the calls that we want there.
#ifndef __NR_clock_gettime64
#define __NR_clock_gettime64 __NR_clock_gettime
#define __NR_futex_time64 __NR_futex
#endif
// PowerPC has _llseek with 64 bits, too, but needs it only with 32.
#if __SIZEOF_POINTER__ == 8 || !defined(__NR__llseek)
#undef __NR__llseek
#define __NR__llseek __NR_lseek
#endif
#if defined(__i386__) || !defined(__NR_mmap2)
#undef __NR_mmap2
#define __NR_mmap2 __NR_mmap
#endif

namespace detail = headstart::detail;

TEST(system, numbers_of_calls) {
  constexpr detail::linux_calls calls = detail::arch::calls;
  CHECK_EQ(calls.read, __NR_read);
  CHECK_EQ(calls.write, __NR_write);
  CHECK_EQ(calls.openat, __NR_openat);
  CHECK_EQ(calls.close, __NR_close);
  CHECK_EQ(calls.lseek, __NR__llseek);
  CHECK_EQ(calls.statx, __NR_statx);
  CHECK_EQ(calls.getdents64, __NR_getdents64);
  CHECK_EQ(calls.mkdirat, __NR_mkdirat);
  CHECK_EQ(calls.unlinkat, __NR_unlinkat);
  CHECK_EQ(calls.renameat2, __NR_renameat2);
  CHECK_EQ(calls.mmap, __NR_mmap2);
  CHECK_EQ(calls.mprotect, __NR_mprotect);
  CHECK_EQ(calls.munmap, __NR_munmap);
  CHECK_EQ(calls.clock_gettime, __NR_clock_gettime64);
  CHECK_EQ(calls.getrandom, __NR_getrandom);
  CHECK_EQ(calls.futex, __NR_futex_time64);
  CHECK_EQ(calls.clone, __NR_clone);
  CHECK_EQ(calls.exit, __NR_exit);
  CHECK_EQ(calls.exit_group, __NR_exit_group);
  CHECK_EQ(calls.sched_yield, __NR_sched_yield);
  CHECK_EQ(calls.sched_getaffinity, __NR_sched_getaffinity);
#ifdef __x86_64__
  CHECK_EQ(158, __NR_arch_prctl);
  CHECK_EQ(0x1002, ARCH_SET_FS);
#elif defined(__i386__)
  CHECK_EQ(90, __NR_mmap);
  CHECK_EQ(243, __NR_set_thread_area);
#elif defined(__arm__)
  CHECK_EQ(0xf0005, __ARM_NR_set_tls);
#endif
}

TEST(system, facts_about_a_file) {
  using ours = detail::linux_statx;
  using theirs = struct statx;
  CHECK_EQ(sizeof(ours), sizeof(theirs));
  CHECK_EQ(offsetof(ours, links), offsetof(theirs, stx_nlink));
  CHECK_EQ(offsetof(ours, mode), offsetof(theirs, stx_mode));
  CHECK_EQ(offsetof(ours, number), offsetof(theirs, stx_ino));
  CHECK_EQ(offsetof(ours, size), offsetof(theirs, stx_size));
  CHECK_EQ(offsetof(ours, seconds), offsetof(theirs, stx_mtime.tv_sec));
  CHECK_EQ(offsetof(ours, nanoseconds), offsetof(theirs, stx_mtime.tv_nsec));
  CHECK_EQ(offsetof(ours, device), offsetof(theirs, stx_dev_major));
}

TEST(system, flags) {
  CHECK_EQ(detail::system::here, AT_FDCWD);
  CHECK_EQ(0x80000, O_CLOEXEC);
  CHECK_EQ(0x80240, O_CLOEXEC | O_CREAT | O_TRUNC);
  CHECK_EQ(0x80440, O_CLOEXEC | O_CREAT | O_APPEND);
  CHECK_EQ(0x800c0, O_CLOEXEC | O_CREAT | O_EXCL);
#ifdef __USE_LARGEFILE64
  CHECK_EQ(static_cast<int>(detail::arch::calls.large_files), O_LARGEFILE);
#endif
  CHECK_EQ(0x100, AT_SYMLINK_NOFOLLOW);
  CHECK_EQ(0x200, AT_REMOVEDIR);
  CHECK_EQ(0x1000, AT_EMPTY_PATH);
  CHECK_EQ(0x7ffU, STATX_BASIC_STATS);
  CHECK_EQ(128, FUTEX_WAIT_PRIVATE);
  CHECK_EQ(129, FUTEX_WAKE_PRIVATE);
  CHECK_EQ(4, EINTR);
  CHECK_EQ(110, ETIMEDOUT);
}
#endif

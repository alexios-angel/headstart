#ifndef HEADSTART_DETAIL_LINUX_CALLS_HPP
#define HEADSTART_DETAIL_LINUX_CALLS_HPP

#include "system_types.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// What Headstart asks Linux for. Each processor has numbers of its own for
/// these calls. One with 32 bits gives the numbers of `mmap2`, `_llseek` and of
/// the forms with a time of 64 bits, such as `futex_time64`.
struct linux_calls {
  long read, write, openat, close, lseek;
  long statx, getdents64, mkdirat, unlinkat, renameat2;
  long mmap, mprotect, munmap;
  long clock_gettime, clock_nanosleep, getrandom;
  long futex, clone, exit, exit_group;
  long sched_yield, sched_getaffinity;
  unsigned large_files; // a flag, O_LARGEFILE
};

/// What the call statx() fills in, the same on all processors.
struct linux_statx {
  [[nodiscard]] constexpr system::file_facts facts() const noexcept {
    return {
        mode,   links,
        number, (device[0] * 0x100000000LL) + device[1],
        size,   (seconds * 1000000000) + nanoseconds,
    };
  }
  unsigned mask, block, attributes[2], links, user, group;
  unsigned short mode;
  unsigned long long number;
  long long size, others[8], seconds;
  unsigned nanoseconds, spare, kind[2], device[2];
  long long rest[14];
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

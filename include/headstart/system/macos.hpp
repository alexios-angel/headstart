#ifndef HEADSTART_SYSTEM_MACOS_HPP
#define HEADSTART_SYSTEM_MACOS_HPP

#include "../detail/c_library.hpp"
#include "../detail/processor.hpp"
#include "../detail/system_types.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// macOS since version 10.12, and its relatives such as iOS. Every program has
/// their library libSystem, and only that one may ask the system. The manual
/// describes its functions in the sections 2 and 3. Files are missing so far.

#ifdef __APPLE__
#define HEADSTART_KNOWS_SYSTEM 1
/// libSystem has all of the C library in it.
#define HEADSTART_SYSTEM_HAS_C 1

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::system {

[[noreturn]] void end_program(int status) HEADSTART_FROM_C(exit);
int *error_number() HEADSTART_FROM_C(__error);
long write_part(int to, const void *from, size_t) HEADSTART_FROM_C(write);
void *map(void *, size_t, int, int, int, long long) HEADSTART_FROM_C(mmap);
int unmap(void *, size_t) HEADSTART_FROM_C(munmap);
int read_clock(int clock, long *to) HEADSTART_FROM_C(clock_gettime);
int yield() HEADSTART_FROM_C(sched_yield);
// These two aren't in the manual, but <sys/ulock.h> of its kernel describes
// them, and libc++ uses them for the same.
int sleep_at(unsigned how, void *place, unsigned long long value,
             unsigned microseconds) HEADSTART_FROM_C(__ulock_wait);
int wake_at(unsigned how, void *place, unsigned long long)
    HEADSTART_FROM_C(__ulock_wake);

using file = int;
/// 0 for the standard input, 1 for the output and 2 for errors.
inline file standard_file(int number) { return number; }
inline answer write_some(file to, const void *from, size_t size) {
  const size_t part = size < 0x7fffffff ? size : 0x7fffffff;
  long done = -1;
  do { // Asks again if a signal has come in between.
    done = system::write_part(to, from, part);
  } while (done < 0 && *system::error_number() == 4);
  return done < 0 ? -*system::error_number() : done;
}

/// Memory full of zeros, or nullptr.
inline void *get_pages(size_t size) {
  void *const place = system::map(nullptr, size, 3, 0x1002, -1, 0);
  return reinterpret_cast<ptrdiff_t>(place) == -1 ? nullptr : place;
}
inline void give_pages_back(void *p, size_t n) { system::unmap(p, n); }

/// Nanoseconds since 1970, or on a clock that never goes back.
inline long long time_now(bool steady) {
  long now[2] = {};
  system::read_clock(steady ? 4 : 0, now);
  return (now[0] * 1000000000LL) + now[1];
}

/// Sleeps while the value is there, until somebody wakes it, or without a
/// reason. Says false when the time is over: nanoseconds, or -1 for no limit.
inline bool wait_while(const int *place, int value, long long most) {
  // 0 microseconds mean that there is no limit, and an hour is enough at once.
  const long long limit = most < 0 ? 0 : (most / 1000) + 1;
  const unsigned part = limit < 3600000000 ? limit : 3600000000;
  return system::sleep_at(0x1000001, const_cast<int *>(place),
                          static_cast<unsigned>(value), part) != -60 ||
         limit != part;
}
inline void wake(const int *place, bool everybody) {
  system::wake_at(everybody ? 0x1000101 : 0x1000001, const_cast<int *>(place),
                  0);
}
inline void give_way() { system::yield(); }

} // namespace detail::system
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

#ifndef HEADSTART_SYSTEM_LINUX_HPP
#define HEADSTART_SYSTEM_LINUX_HPP

#include "../detail/processor.hpp"
#include "../detail/system_types.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Linux since version 5.1, as section 2 of its manual describes it. Nothing
/// here throws.

#if defined(__linux__) && defined(HEADSTART_ENTRY)
#define HEADSTART_KNOWS_SYSTEM 1

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::system {

using arch::call;
using arch::calls;

// These two are in the C library, and in start.hpp for a program without one.
[[noreturn]] void end_program(int status) __asm__("exit");
int read_clock(int clock, long long *to) __asm__("clock_gettime");

using file = int;
inline constexpr file here = -100; // the folder in which the program runs
/// 0 for the standard input, 1 for the output and 2 for errors.
inline file standard_file(int number) { return number; }

inline answer open_file(path name, purpose what, opened how) {
  constexpr unsigned flags[] = {0x80000, 0x80240, 0x80440, 0x800c0};
  return call(calls.openat, here, name, what | flags[how] | arch::large_files,
              0666);
}
// It isn't asked again: the number may already belong to another file.
inline answer close_file(file f) { return arch::system_call(calls.close, {f}); }
inline answer read_some(file from, void *to, size_t size) {
  return call(calls.read, from, to, size);
}
inline answer write_some(file to, const void *from, size_t size) {
  return call(calls.write, to, from, size);
}
/// Goes to a place in a file, counted from its begin (0), from the place now
/// (1) or from its end (2), and says where that is.
inline answer move_to(file f, long long place, int from) {
  if constexpr (sizeof(long) == 8) {
    return call(calls.lseek, f, place, from);
  }
  long long now = 0;
  const answer done =
      call(calls.lseek, f, static_cast<unsigned long long>(place) >> 32U, place,
           &now, from);
  return done.failed() ? done : now;
}

/// Facts about a name, or about what it leads to if it is a link. An empty name
/// stands for the open file.
inline answer facts_of(file f, path name, bool follow, file_facts &facts) {
  const int how = (follow ? 0 : 0x100) + (f == here ? 0 : 0x1000);
  linux_statx all{};
  const answer done = call(calls.statx, f, name, how, 0x7ff, &all);
  facts = all.facts();
  return done;
}
inline answer remove_name(path name, bool is_folder) {
  return call(calls.unlinkat, here, name, is_folder ? 0x200 : 0);
}
inline answer rename_file(path from, path to) {
  return call(calls.renameat2, here, from, here, to, 0);
}
inline answer make_folder(path n) { return call(calls.mkdirat, here, n, 0777); }

/// A folder that is open, with some of its names.
struct folder {
  file from;
  long at = 0, end = 0;
  alignas(8) char names[2024] = {};
};
/// Gives the next name in a folder and says 1, or 0 at the end.
inline answer next_name(folder &in, path &name) {
  if (in.at == in.end) {
    in.at = 0;
    in.end = call(calls.getdents64, in.from, in.names, sizeof(in.names));
    if (in.end <= 0) {
      return in.end;
    }
  }
  name = in.names + in.at + 19;
  in.at += *reinterpret_cast<const unsigned short *>(name - 3);
  return 1;
}

/// Memory full of zeros, or nullptr.
inline void *get_pages(size_t size) {
  const long place = call(calls.mmap, 0, size, 3, 0x22, -1, 0);
  // NOLINTNEXTLINE(performance-no-int-to-ptr): that is how Linux gives it.
  return place < 0 && place > -4096 ? nullptr : reinterpret_cast<void *>(place);
}
inline void give_pages_back(void *p, size_t n) { call(calls.munmap, p, n); }

/// Nanoseconds since 1970, or on a clock that never goes back.
inline long long time_now(bool steady) {
  long long now[2] = {};
  sizeof(long) == 8 ? system::read_clock(steady ? 1 : 0, now)
                    : call(calls.clock_gettime, steady ? 1 : 0, now);
  return (now[0] * 1000000000) + now[1];
}
inline void sleep_for(long long nanoseconds) {
  long long left[2] = {nanoseconds / 1000000000, nanoseconds % 1000000000};
  call(calls.clock_nanosleep, 1, 0, left, left);
}
inline answer random_bytes(void *to, size_t size) {
  return call(calls.getrandom, to, size, 0);
}

/// Sleeps while the value is there, until somebody wakes it, or without a
/// reason. Says false when the time is over: nanoseconds, or -1 for no limit.
inline bool wait_while(const int *place, int value, long long most = -1) {
  const long long limit[2] = {most / 1000000000, most % 1000000000};
  const long until = most < 0 ? 0 : arch::word(limit);
  return arch::system_call(calls.futex,
                           {arch::word(place), 128, value, until}) != -110;
}
inline void wake(const int *place, bool everybody) {
  call(calls.futex, place, 129, everybody ? 0x7fffffff : 1);
}
inline void give_way() { call(calls.sched_yield); }
inline int count_processors() {
  unsigned long mask[128] = {};
  int count = 0;
  call(calls.sched_getaffinity, 0, sizeof(mask), mask);
  for (const unsigned long bits : mask) {
    count += __builtin_popcountl(bits);
  }
  return count;
}

} // namespace detail::system
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

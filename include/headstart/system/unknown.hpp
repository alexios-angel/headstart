#ifndef HEADSTART_SYSTEM_UNKNOWN_HPP
#define HEADSTART_SYSTEM_UNKNOWN_HPP

#include "../detail/processor.hpp"
#include "../detail/system_types.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// For a system or a processor that has no file here yet, or for a program
/// without any system. Threads wait for each other all the same, by looking
/// again and again. There is no memory, and nothing else either.

#ifndef HEADSTART_KNOWS_SYSTEM
namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::system {

inline bool wait_while(const int *, int, long long) {
  arch::relax();
  return true;
}
inline void wake(const int *, bool) {}
inline void give_way() { arch::relax(); }
/// There is no clock. Whoever asks for the time waits for something, so each
/// question counts as a microsecond, and a wait with an end has one.
HEADSTART_ONE_PER_PROGRAM inline unsigned questions = 0;
inline long long time_now(bool) {
  return 1000LL * __atomic_add_fetch(&questions, 1, __ATOMIC_RELAXED);
}
inline void *get_pages(size_t) { return nullptr; }
inline void give_pages_back(void *, size_t) {}
using file = int;
inline file standard_file(int number) { return number; }
/// Fails with POSIX's error of input and output.
inline answer write_some(file, const void *, size_t) { return -5; }
[[noreturn]] inline void end_program(int) { HEADSTART_ABORT("the end"); }
inline int count_processors() { return 0; } // Nobody knows.

} // namespace detail::system
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

#ifndef HEADSTART_SYSTEM_UNKNOWN_HPP
#define HEADSTART_SYSTEM_UNKNOWN_HPP

#include "../detail/processor.hpp"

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

inline bool wait_while(const int *, int, long long = -1) {
  arch::relax();
  return true;
}
inline void wake(const int *, bool) {}
inline void give_way() { arch::relax(); }
inline void *get_pages(size_t) { return nullptr; }
[[noreturn]] inline void end_program(int) { HEADSTART_ABORT("the end"); }

} // namespace detail::system
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

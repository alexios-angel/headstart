#ifndef HEADSTART_DETAIL_THREADS_HPP
#define HEADSTART_DETAIL_THREADS_HPP

#include "../system/unix_threads.hpp"
#include "../system/windows_threads.hpp"
#include "deadline.hpp"
#include "errc.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Threads of the system. A file for one is empty in a program for another.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::threads {

#ifndef HEADSTART_SYSTEM_HAS_THREADS
inline int begin(size_t *, const void *, void *(*)(void *), void *) {
  return static_cast<int>(errc::function_not_supported);
}
inline int join_for(size_t, void **) { return 0; }
inline int detach(size_t) { return 0; }
inline size_t self() { return 1; }
constexpr size_t id_of(size_t thread) { return thread; }
constexpr size_t handle_of(size_t thread) { return thread; }
#endif

/// Waits until a thread has ended. POSIX doesn't say what happens to a thread
/// that waits for itself, so this asks first.
inline int join(size_t thread) {
  return threads::id_of(thread) == threads::self()
             ? static_cast<int>(errc::resource_deadlock_would_occur)
             : threads::join_for(thread, nullptr);
}

/// Sleeps until the end. Nobody wakes it, because nobody else knows the place.
inline void sleep(const deadline &end) noexcept {
  const int never = 0;
  for (long long left = end.left(); left != 0; left = end.left()) {
    system::wait_while(&never, 0, left);
  }
}

} // namespace detail::threads
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

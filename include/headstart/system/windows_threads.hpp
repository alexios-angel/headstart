#ifndef HEADSTART_SYSTEM_WINDOWS_THREADS_HPP
#define HEADSTART_SYSTEM_WINDOWS_THREADS_HPP

#include "../detail/c_library.hpp"
#include "../detail/errc.hpp"
#include "../detail/size.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Threads of Windows with 64 bits. Two values stand for one there: a handle,
/// which others need to wait for it, and a number, which it knows of itself.

#if defined(_WIN64) && !HEADSTART_MSVC
#define HEADSTART_SYSTEM_HAS_THREADS 1

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::threads {

// The C library has to know its threads, so it begins them. start.hpp has the
// same function for a program without one. It gives a handle, or 0.
size_t begin_thread(void *rules, unsigned stack, void *(*run)(void *),
                    void *with, unsigned how, unsigned *number)
    HEADSTART_FROM_C(_beginthreadex);
unsigned long wait_for(size_t handle, unsigned long milliseconds)
    HEADSTART_FROM_C(WaitForSingleObject);
int close(size_t handle) HEADSTART_FROM_C(CloseHandle);
unsigned long number_of_this() HEADSTART_FROM_C(GetCurrentThreadId);

/// A thread is both values, with the handle in the upper half. Neither has more
/// than 32 bits, or programs of 32 and 64 bits couldn't share them.
constexpr size_t id_of(size_t thread) { return thread & 0xffffffff; }
constexpr size_t handle_of(size_t thread) { return thread >> 32U; }

inline int begin(size_t *made, const void *, void *(*run)(void *), void *with) {
  unsigned number = 0;
  const size_t handle =
      threads::begin_thread(nullptr, 0, run, with, 0, &number);
  *made = (handle << 32U) + number;
  return handle != 0 ? 0
                     : static_cast<int>(errc::resource_unavailable_try_again);
}
inline size_t self() { return threads::number_of_this(); }
inline int detach(size_t thread) {
  threads::close(threads::handle_of(thread));
  return 0;
}
inline int join(size_t thread) {
  if (threads::id_of(thread) == threads::self()) {
    return static_cast<int>(errc::resource_deadlock_would_occur);
  }
  threads::wait_for(threads::handle_of(thread), 0xffffffff);
  return threads::detach(thread);
}

} // namespace detail::threads
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

#ifndef HEADSTART_DETAIL_THREADS_HPP
#define HEADSTART_DETAIL_THREADS_HPP

#include "deadline.hpp"
#include "errc.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Threads of the system.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::threads {

#if defined(__unix__) || defined(__APPLE__)
#define HEADSTART_HAS_THREAD_KEYS 1
// Every Unix has these in its C library, and start.hpp doesn't have them yet.
// What stands for a thread is a number or an address, depending on the system,
// and a function gets both in the same way. An answer that isn't 0 is an error.
int begin(size_t *made, const void *how, void *(*run)(void *), void *with)
    HEADSTART_FROM_C(pthread_create);
int join_for(size_t number, void **result) HEADSTART_FROM_C(pthread_join);
int detach(size_t number) HEADSTART_FROM_C(pthread_detach);
size_t self() HEADSTART_FROM_C(pthread_self);
inline int join(size_t thread) { return threads::join_for(thread, nullptr); }

/// Has a value for each thread. When a thread ends, the system calls a function
/// with its value, up to four times if the function sets a new one.
#ifdef __APPLE__
using key = unsigned long;
#else
using key = unsigned;
#endif
int make_key(key *made, void (*at_the_end)(void *))
    HEADSTART_FROM_C(pthread_key_create);
int set_value(key, const void *value) HEADSTART_FROM_C(pthread_setspecific);
void *value_of(key) HEADSTART_FROM_C(pthread_getspecific);
int at_the_end_of_the_program(void (*run)()) HEADSTART_FROM_C(atexit);
#else
inline int begin(size_t *, const void *, void *(*)(void *), void *) {
  return static_cast<int>(errc::function_not_supported);
}
inline int join(size_t) { return 0; }
inline int detach(size_t) { return 0; }
inline size_t self() { return 1; }
#endif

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

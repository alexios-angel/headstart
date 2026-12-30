#ifndef HEADSTART_SYSTEM_UNIX_THREADS_HPP
#define HEADSTART_SYSTEM_UNIX_THREADS_HPP

#include "../detail/c_library.hpp"
#include "../detail/size.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Threads of every Unix. They are in its C library, and start.hpp has the same
/// functions for Linux. POSIX describes them.

#if defined(__unix__) || defined(__APPLE__)
#define HEADSTART_SYSTEM_HAS_THREADS 1
#define HEADSTART_HAS_THREAD_KEYS 1

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::threads {

// What stands for a thread is a number or an address, depending on the system,
// and a function gets both in the same way. An answer that isn't 0 is an error.
int begin(size_t *made, const void *how, void *(*run)(void *), void *with)
    HEADSTART_FROM_C(pthread_create);
int join_for(size_t number, void **result) HEADSTART_FROM_C(pthread_join);
int detach(size_t number) HEADSTART_FROM_C(pthread_detach);
size_t self() HEADSTART_FROM_C(pthread_self);
inline int join(size_t thread) { return threads::join_for(thread, nullptr); }
/// The same value is good for joining and for comparing.
constexpr size_t id_of(size_t thread) { return thread; }
constexpr size_t handle_of(size_t thread) { return thread; }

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

} // namespace detail::threads
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

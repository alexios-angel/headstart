#ifndef HEADSTART_DETAIL_START_THREAD_STATE_HPP
#define HEADSTART_DETAIL_START_THREAD_STATE_HPP

#include "lock_word.hpp"
#include "start_steps.hpp"
#include "threads.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What a program without a C library knows about each of its threads, and what
/// a thread does at its end.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::start {

/// The number that guards the stack. Some processors have it beside the
/// thread-local variables, and compilers look for it there.
HEADSTART_KEPT size_t stack_guard __asm__("__stack_chk_guard");
/// Takes the first byte of the guard away, as glibc does. A text that goes too
/// far ends at this 0, so it can't show the number or write it once more.
inline constexpr size_t guard_mask =
    HEADSTART_BIG_ENDIAN != 0 ? ~size_t{0} >> 8U : ~size_t{0xff};
/// For a function that sets the pointer to these variables.
#if HEADSTART_GCC == 10
#define HEADSTART_UNGUARDED __attribute__((__optimize__("no-stack-protector")))
#else
#define HEADSTART_UNGUARDED __attribute__((__no_stack_protector__))
#endif

/// What is called with a thread's value of each key when the thread ends. POSIX
/// wants at least so many keys.
inline constexpr unsigned most_keys = 128;
inline void (*ends_of_keys[most_keys])(void *) = {};
inline unsigned keys_made = 0;

struct alignas(64) thread_state {
  /// Ends the thread-local variables, and gives away the values. Whatever is
  /// called may make more of both, so this begins again, but not for ever.
  void end() {
    for (int round = 0; round < 4; ++round) {
      variables.run();
      for (unsigned key = 0; key < most_keys; ++key) {
        give_away(key);
      }
    }
    variables.run();
  }

  int alive = 1; // The system writes 0 here when the thread is over.
  void *(*run)(void *) = nullptr;
  void *with = nullptr;         // what `run` gets, and in the end what it gives
  void *pointer = nullptr;      // for the thread-local variables
  thread_state *next = nullptr; // among those that nobody will join
  ending variables;             // the destructors of thread-local variables
  void *values[most_keys] = {};

private:
  void give_away(unsigned key) {
    void (*const finish)(void *) = ends_of_keys[key];
    void *const value = values[key];
    if (value != nullptr && finish != nullptr) {
      values[key] = nullptr;
      finish(value);
    }
  }
};
inline thread_state first_thread;
inline thread_local thread_state *current = &first_thread;
inline thread_state *state_of(size_t number) {
  // NOLINTNEXTLINE(performance-no-int-to-ptr): others know it by this number.
  return reinterpret_cast<thread_state *>(number);
}

/// Threads that nobody will join. None of them can give its own stack back, so
/// the next thread that begins does it for those that are over.
class lone_threads {
public:
  void add(thread_state *thread) {
    lock_.lock(atoms::no_end{});
    thread->next = newest_;
    newest_ = thread;
    lock_.unlock();
  }
  /// The function gives the memory of one thread back to the system.
  void give_back_the_dead(void (*give_back)(thread_state *)) {
    lock_.lock(atoms::no_end{});
    thread_state **link = &newest_;
    while (*link != nullptr) {
      thread_state *const thread = *link;
      if (__atomic_load_n(&thread->alive, __ATOMIC_ACQUIRE) == 0) {
        *link = thread->next;
        give_back(thread);
      } else {
        link = &thread->next;
      }
    }
    lock_.unlock();
  }

private:
  lock_word lock_;
  thread_state *newest_ = nullptr;
};
inline lone_threads nobody_joins;

/// Compilers call it for each thread-local variable with a destructor.
int add_variable(void (*)(void *), void *, void *)
    HEADSTART_FROM_C(__cxa_thread_atexit);
HEADSTART_KEPT int add_variable(void (*end)(void *), void *variable, void *) {
  return current->variables.add({end, variable}) ? 0 : -1;
}

} // namespace detail::start

namespace detail::threads {

HEADSTART_KEPT size_t self() {
  return reinterpret_cast<size_t>(start::current);
}
HEADSTART_KEPT int detach(size_t number) {
  start::nobody_joins.add(start::state_of(number));
  return 0;
}
HEADSTART_KEPT int make_key(key *made, void (*at_the_end)(void *)) {
  const unsigned number =
      __atomic_fetch_add(&start::keys_made, 1, __ATOMIC_RELAXED);
  if (number >= start::most_keys) {
    return static_cast<int>(errc::resource_unavailable_try_again);
  }
  start::ends_of_keys[number] = at_the_end;
  *made = number;
  return 0;
}
HEADSTART_KEPT int set_value(key number, const void *value) {
  start::current->values[number] = const_cast<void *>(value);
  return 0;
}
HEADSTART_KEPT void *value_of(key number) {
  return start::current->values[number];
}

} // namespace detail::threads
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

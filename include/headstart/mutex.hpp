#ifndef HEADSTART_MUTEX_HPP
#define HEADSTART_MUTEX_HPP

#include "detail/invoke.hpp"
#include "detail/lock_word.hpp"
#include "detail/movable_lock.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Locks, so that only one thread at a time uses what they guard.
///
///     hs::mutex door;
///     int visitors = 0;
///     void enter() {
///       const hs::lock_guard guard(door);
///       ++visitors;
///     }
///
/// They also work in a constant. There is only one thread, so to wait for a
/// lock that is taken is an error.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

template <class Word> class mutex_of {
public:
  constexpr mutex_of() noexcept = default;
  mutex_of(const mutex_of &) = delete;
  mutex_of &operator=(const mutex_of &) = delete;

  constexpr void lock() noexcept { word.lock(atoms::no_end{}); }
  constexpr bool try_lock() noexcept { return word.try_lock(); }
  constexpr void unlock() noexcept { word.unlock(); }

protected:
  Word word;
};
template <class Word> class timed_mutex_of : public mutex_of<Word> {
public:
  /// Says false if the time is over before the mutex is free.
  template <class Duration, duration_only<Duration> = 0>
  constexpr bool try_lock_for(const Duration &longest) {
    return this->word.lock(deadline(longest));
  }
  template <class Moment, moment_only<Moment> = 0>
  constexpr bool try_lock_until(const Moment &when) {
    return detail::try_until(
        when, [&](const deadline &end) { return this->word.lock(end); });
  }
};

} // namespace detail

/// Only one thread at a time can lock it. The others wait.
class mutex : public detail::mutex_of<detail::lock_word> {};
/// The thread that has locked it can do so again, and then has to unlock it as
/// often.
class recursive_mutex : public detail::mutex_of<detail::counting_lock_word> {};
/// A mutex for which a thread can wait a while, and then give up.
class timed_mutex : public detail::timed_mutex_of<detail::lock_word> {};
class recursive_timed_mutex
    : public detail::timed_mutex_of<detail::counting_lock_word> {};

/// Locks a mutex as long as it lives.
template <class Mutex> class [[nodiscard]] lock_guard {
public:
  using mutex_type = Mutex;
  constexpr explicit lock_guard(Mutex &mutex) : mutex_(mutex) { mutex_.lock(); }
  /// This thread has locked the mutex already.
  constexpr lock_guard(Mutex &mutex, adopt_lock_t) noexcept : mutex_(mutex) {}
  lock_guard(const lock_guard &) = delete;
  lock_guard &operator=(const lock_guard &) = delete;
  HEADSTART_CONSTEXPR20 ~lock_guard() { mutex_.unlock(); }

private:
  Mutex &mutex_;
};

namespace detail {

template <class Last> constexpr int try_all(Last &last) {
  return last.try_lock() ? -1 : 0;
}
/// Tries to lock all. Gives -1 if it could, and else the number of the one that
/// is taken, and unlocks the others.
template <class First, class... Rest>
HEADSTART_CONSTEXPR20 int try_all(First &first, Rest &...rest) {
  unique_lock<First> guard(first, try_to_lock);
  if (!guard) {
    return 0;
  }
  const int taken = detail::try_all(rest...);
  if (taken != -1) {
    return taken + 1;
  }
  guard.release();
  return -1;
}
/// Waits for the one with this number and tries the others. The number that it
/// gives if one is taken counts from there on.
template <class First, class... Rest>
HEADSTART_CONSTEXPR20 int lock_from(int number, First &first, Rest &...rest) {
  if (number != 0) {
    return detail::lock_from(number - 1, rest..., first);
  }
  unique_lock<First> guard(first);
  const int taken = detail::try_all(rest...);
  if (taken != -1) {
    return taken + 1;
  }
  guard.release();
  return -1;
}
template <class... Mutexes>
using several = enable_if_t<(sizeof...(Mutexes) > 1), int>;

} // namespace detail

/// Tries to lock all. Gives -1 if it could, and else the number of the first
/// one that is taken. Then it has locked none.
template <class... Mutexes, detail::several<Mutexes...> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 int try_lock(Mutexes &...all) {
  return detail::try_all(all...);
}
/// Locks all, in whatever order they become free. So two threads that name them
/// in different orders don't wait for each other for ever.
template <class... Mutexes, detail::several<Mutexes...> = 0>
HEADSTART_CONSTEXPR20 void lock(Mutexes &...all) {
  constexpr int count = sizeof...(Mutexes);
  int first = 0;
  while (true) {
    const int taken = detail::lock_from(first, all...);
    if (taken == -1) {
      return;
    }
    // The next round waits for that one. Nobody waits while it has another.
    first = (first + taken) % count;
    if (!is_constant_evaluated()) {
      detail::system::give_way();
    }
  }
}

namespace detail {
template <class... Mutexes> struct all_of {
  constexpr void unlock() noexcept {}
};
template <class First, class... Rest> struct all_of<First, Rest...> {
  First &first;
  HEADSTART_NO_UNIQUE_ADDRESS all_of<Rest...> rest;
  constexpr explicit all_of(First &one, Rest &...others) noexcept
      : first(one), rest(others...) {}
  constexpr void unlock() {
    first.unlock();
    rest.unlock();
  }
};
/// Only for one mutex there is a mutex_type.
template <class... Mutexes> struct scoped_type {};
template <class Mutex> struct scoped_type<Mutex> {
  using mutex_type = Mutex;
};
} // namespace detail

/// Locks any number of mutexes as long as it lives, without a deadlock.
template <class... Mutexes>
class [[nodiscard]] scoped_lock : public detail::scoped_type<Mutexes...> {
public:
  constexpr explicit scoped_lock(Mutexes &...all) : all_(all...) {
    if constexpr (sizeof...(Mutexes) == 1) {
      (all.lock(), ...);
    } else if constexpr (sizeof...(Mutexes) > 1) {
      headstart::lock(all...);
    }
  }
  /// This thread has locked all of them already.
  constexpr explicit scoped_lock(adopt_lock_t, Mutexes &...all) noexcept
      : all_(all...) {}
  scoped_lock(const scoped_lock &) = delete;
  scoped_lock &operator=(const scoped_lock &) = delete;
  HEADSTART_CONSTEXPR20 ~scoped_lock() { all_.unlock(); }

private:
  detail::all_of<Mutexes...> all_;
};

namespace detail {
/// It isn't constexpr, so a compiler shows its name.
inline void this_constant_calls_a_function_again_that_should_run_once() {}

/// Whether something has been done. 0 is no and 3 is yes. 1 is that a thread is
/// doing it, and 2 that others may sleep until it is done.
class once_word {
public:
  [[nodiscard]] constexpr bool is_done() const noexcept {
    return atoms::load(state_, memory_order::acquire) == 3;
  }
  /// Says whether this thread has to do it. If another one is on it, this waits
  /// for the end.
  constexpr bool begin() noexcept {
    if (change(0, 1)) {
      return true;
    }
    if (is_constant_evaluated()) {
      this_constant_calls_a_function_again_that_should_run_once();
      return false;
    }
    return wait_or_begin();
  }
  /// It is done, or it failed and another thread has to do it.
  constexpr void end(bool done) noexcept {
    const int next = done ? 3 : 0;
    if (atoms::exchange(state_, next, memory_order::release) == 2) {
      system::wake(&state_, true);
    }
  }

private:
  constexpr bool change(int from, int to) noexcept {
    return atoms::compare_exchange(
        state_, from, to, {memory_order::acquire, memory_order::acquire});
  }
  HEADSTART_COLD bool wait_or_begin() noexcept {
    int now = 1;
    for (int look = 0; now != 3; ++look) {
      now = atoms::real_load(state_, memory_order::acquire);
      if (now == 0 && change(0, 1)) {
        return true;
      }
      if (look < atoms::looks) {
        arch::relax();
      } else if (now == 2 || (now == 1 && change(1, 2))) {
        system::wait_while(&state_, 2, -1);
      }
    }
    return false;
  }

  int state_ = 0;
};
/// Says what became of it, also if the function threw something.
struct once_end {
  once_word &word;
  bool done = false;
  once_end(const once_end &) = delete;
  once_end &operator=(const once_end &) = delete;
  constexpr explicit once_end(once_word &of) noexcept : word(of) {}
  HEADSTART_CONSTEXPR20 ~once_end() { word.end(done); }
};

/// The part of call_once() that is only for the first time.
template <class F, class... Args>
HEADSTART_COLD HEADSTART_CONSTEXPR20 void first_call(once_word &word, F &&f,
                                                     Args &&...args) {
  if (word.begin()) {
    once_end end(word);
    detail::invoke(static_cast<F &&>(f), static_cast<Args &&>(args)...);
    end.done = true;
  }
}
} // namespace detail

/// Remembers whether call_once() has called something.
class once_flag {
public:
  constexpr once_flag() noexcept = default;
  once_flag(const once_flag &) = delete;
  once_flag &operator=(const once_flag &) = delete;

private:
  template <class F, class... Args>
  friend HEADSTART_CONSTEXPR20 void call_once(once_flag &flag, F &&f,
                                              Args &&...args);
  detail::once_word word_;
};
/// Calls a function if nobody has done so with this flag. All other threads
/// wait until it returns. If it throws, the next one tries it.
template <class F, class... Args>
HEADSTART_CONSTEXPR20 void call_once(once_flag &flag, F &&f, Args &&...args) {
  if (!flag.word_.is_done()) {
    detail::first_call(flag.word_, static_cast<F &&>(f),
                       static_cast<Args &&>(args)...);
  }
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

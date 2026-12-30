#ifndef HEADSTART_CONDITION_VARIABLE_HPP
#define HEADSTART_CONDITION_VARIABLE_HPP

#include "detail/threads.hpp"
#include "mutex.hpp"
#include "stop_token.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Threads that wait until another one tells them that something has changed.
///
///     hs::mutex door;
///     hs::condition_variable arrived;
///     bool letter = false;
///     void wait_for_the_letter() {
///       hs::unique_lock guard(door);
///       arrived.wait(guard, [] { return letter; });
///     }

namespace headstart {
inline namespace HEADSTART_ABI {

/// Why a thread doesn't wait any more.
enum class cv_status { no_timeout, timeout };

namespace detail {

/// It isn't constexpr, so a compiler shows its name.
inline void nobody_can_notify_a_condition_variable_in_this_constant() {}

/// Where threads wait for a notice. Each notice changes a number, and a thread
/// that waits reads this number while it still has its lock. So it misses no
/// notice of somebody who takes the lock after it.
class waiting_room {
public:
  constexpr waiting_room() noexcept = default;
  waiting_room(const waiting_room &) = delete;
  waiting_room &operator=(const waiting_room &) = delete;
  /// All threads have been told, but some may not have left yet.
  HEADSTART_CONSTEXPR20 ~waiting_room() {
    if (atoms::load(inside_, memory_order::acquire) != 0) {
      wait_until_empty();
    }
  }

  constexpr void notify(bool everybody) noexcept {
    // A thread that somebody wants to tell something has counted itself before
    // it let go of the lock.
    if (atoms::load(inside_, memory_order::relaxed) != 0) {
      atoms::fetch<atoms::change::plus>(notices_, 1, memory_order::relaxed);
      atoms::notify(notices_, everybody);
    }
  }
  /// Wakes all threads after a request to stop, which nobody makes under the
  /// lock. A thread that wants to sleep counts itself and looks at the request
  /// then. Both have a fence in between, as in atoms::real_notify().
  constexpr void notify_of_stop() noexcept {
    if (!is_constant_evaluated()) {
      __atomic_thread_fence(__ATOMIC_SEQ_CST);
    }
    notify(true);
  }

  /// Unlocks, waits for a notice, and locks again. Says false if none came
  /// before the end.
  template <class Lock, class End>
  constexpr bool wait(Lock &lock, const End &end) {
    if (!is_constant_evaluated()) {
      return real_wait(lock, end);
    }
    if (!end.comes()) {
      nobody_can_notify_a_condition_variable_in_this_constant();
    }
    // clang calls both functions in `a ? f() : g()` if a constant could call
    // both. With this it can't, unless the lock is a part of that constant.
    lock.unlock();
    lock.lock();
    return false;
  }

private:
  /// Added to the number of threads when the object is about to go.
  static constexpr int closing = 0x40000000;

  /// Counts a thread. The last one to leave tells the destructor, and only
  /// needs the address for that.
  struct visit {
    int &inside;
    explicit visit(int &room) noexcept : inside(room) {
      atoms::real_fetch<atoms::change::plus>(inside, 1, memory_order::relaxed);
    }
    visit(const visit &) = delete;
    visit &operator=(const visit &) = delete;
    ~visit() {
      if (atoms::real_fetch<atoms::change::minus>(
              inside, 1, memory_order::release) == closing + 1) {
        atoms::real_notify(inside, true);
      }
    }
  };

  template <class Lock, class End> bool real_wait(Lock &lock, const End &end) {
    bool told = false;
    {
      const visit now(inside_);
      const int before = atoms::real_load(notices_, memory_order::relaxed);
      lock.unlock();
      told = sleep(before, end);
    }
    lock_again(lock);
    return told;
  }
  /// The system may wake this thread for a notice that came before it, and then
  /// it doesn't wake the one that was meant. So every wake counts as a notice,
  /// also if the number is still the same.
  template <class End> bool sleep(int before, const End &end) noexcept {
    for (int look = 0; look < atoms::looks; ++look) {
      if (atoms::real_load(notices_, memory_order::relaxed) != before) {
        return true;
      }
      arch::relax();
    }
    const atoms::sleeper counted(atoms::beds[atoms::slot_of(&notices_)]);
    const long long left = end.left();
    return left != 0 && system::wait_while(&notices_, before, left);
  }
  /// If this fails, the program ends: nobody can go on without the lock.
  template <class Lock> static void lock_again(Lock &lock) noexcept {
    lock.lock();
  }

  HEADSTART_COLD void wait_until_empty() noexcept {
    int now = closing + atoms::real_fetch<atoms::change::plus>(
                            inside_, closing, memory_order::acquire);
    while (now != closing) {
      atoms::real_wait(inside_, now, memory_order::acquire);
      now = atoms::real_load(inside_, memory_order::acquire);
    }
  }

  int notices_ = 0;
  int inside_ = 0;
};

/// The end of a wait that a request to stop ends as well.
template <class End> struct end_or_stop {
  [[nodiscard]] long long left() const noexcept {
    return token.stop_requested() ? 0 : end.left();
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool comes() const noexcept {
    return end.comes() || token.stop_requested();
  }
  End end;
  const stop_token &token;
};
template <class End> end_or_stop(End, const stop_token &) -> end_or_stop<End>;

/// A condition variable for locks that can be used as an `Allowed`, or for all
/// if that is void.
template <class Allowed> class condition_of {
  template <class Lock>
  using allowed = enable_if_t<
      is_same_v<Allowed, void> || is_convertible_v<Lock *, Allowed *>, int>;

public:
  /// Wakes one of the threads that wait.
  constexpr void notify_one() noexcept { room.notify(false); }
  constexpr void notify_all() noexcept { room.notify(true); }

  /// Unlocks, waits for a notice, and locks again. It may also return without a
  /// notice, so the caller has to look whether there is what it waits for.
  template <class Lock, allowed<Lock> = 0> constexpr void wait(Lock &lock) {
    room.wait(lock, atoms::no_end{});
  }
  /// Waits until `ready` says true.
  template <class Lock, class Ready, allowed<Lock> = 0>
  constexpr void wait(Lock &lock, Ready ready) {
    while (!ready()) {
      wait(lock);
    }
  }

  template <class Lock, class Duration, allowed<Lock> = 0,
            duration_only<Duration> = 0>
  constexpr cv_status wait_for(Lock &lock, const Duration &longest) {
    return room.wait(lock, deadline(longest)) ? cv_status::no_timeout
                                              : cv_status::timeout;
  }
  /// Gives what `ready` says at the end.
  template <class Lock, class Duration, class Ready, allowed<Lock> = 0,
            duration_only<Duration> = 0>
  constexpr bool wait_for(Lock &lock, const Duration &longest, Ready ready) {
    const deadline end(longest);
    while (!ready()) {
      if (!room.wait(lock, end)) {
        return ready();
      }
    }
    return true;
  }

  // If the clock of the moment is behind, this returns without a notice. If it
  // waited again, it could miss one meanwhile.
  template <class Lock, class Moment, allowed<Lock> = 0,
            moment_only<Moment> = 0>
  constexpr cv_status wait_until(Lock &lock, const Moment &when) {
    return room.wait(lock, detail::deadline_at(when)) || !detail::is_over(when)
               ? cv_status::no_timeout
               : cv_status::timeout;
  }
  template <class Lock, class Moment, class Ready, allowed<Lock> = 0,
            moment_only<Moment> = 0>
  constexpr bool wait_until(Lock &lock, const Moment &when, Ready ready) {
    while (!ready()) {
      if (wait_until(lock, when) == cv_status::timeout) {
        return ready();
      }
    }
    return true;
  }

protected:
  waiting_room room;
};

} // namespace detail

/// Threads wait here with a unique_lock<mutex>.
class condition_variable : public detail::condition_of<unique_lock<mutex>> {};
/// Threads wait here with any lock that has a lock() and an unlock(). This one
/// isn't slower than the other.
///
/// Its waits can also end when somebody asks a token to stop. Those give what
/// `ready` says at the end.
class condition_variable_any : public detail::condition_of<void> {
public:
  using condition_of::wait;
  using condition_of::wait_for;
  using condition_of::wait_until;

  template <class Lock, class Ready>
  HEADSTART_CONSTEXPR20 bool wait(Lock &lock, stop_token token, Ready ready) {
    const detail::end_or_stop end{detail::atoms::no_end{}, token};
    return wait_or_stop(token, ready, [&] { return room.wait(lock, end); });
  }
  template <class Lock, class Duration, class Ready,
            detail::duration_only<Duration> = 0>
  HEADSTART_CONSTEXPR20 bool wait_for(Lock &lock, stop_token token,
                                      const Duration &longest, Ready ready) {
    const detail::end_or_stop end{detail::deadline(longest), token};
    return wait_or_stop(token, ready, [&] { return room.wait(lock, end); });
  }
  template <class Lock, class Moment, class Ready,
            detail::moment_only<Moment> = 0>
  HEADSTART_CONSTEXPR20 bool wait_until(Lock &lock, stop_token token,
                                        const Moment &when, Ready ready) {
    return wait_or_stop(token, ready, [&] {
      const detail::end_or_stop end{detail::deadline_at(when), token};
      return room.wait(lock, end) || !detail::is_over(when);
    });
  }

private:
  /// `wait_once` says false when there is no reason to wait again.
  template <class Ready, class WaitOnce>
  HEADSTART_CONSTEXPR20 bool wait_or_stop(const stop_token &token, Ready &ready,
                                          const WaitOnce &wait_once) {
    stop_callback wake(token, [this] { room.notify_of_stop(); });
    while (!token.stop_requested()) {
      if (ready()) {
        return true;
      }
      if (!wait_once()) {
        break;
      }
    }
    return ready();
  }
};

#ifdef HEADSTART_HAS_THREAD_KEYS
namespace detail {

/// What a thread tells others when it ends, and what it said it would before.
struct last_notice {
  condition_variable &changed;
  mutex &door;
  last_notice *before;
  bool postponed;
};
HEADSTART_ONE_PER_PROGRAM inline once_flag last_notices_known;
HEADSTART_ONE_PER_PROGRAM inline threads::key last_notices = 0;

/// The system calls this with the newest notice of a thread that ends. Some
/// systems end the thread-local variables only after the first call, so the
/// notices wait for the second one.
inline void give_last_notices(void *newest) {
  auto *notice = static_cast<last_notice *>(newest);
  if (!notice->postponed) {
    notice->postponed = true;
    threads::set_value(last_notices, notice);
    return;
  }
  while (notice != nullptr) {
    last_notice *const before = notice->before;
    notice->changed.notify_all();
    notice->door.unlock();
    delete notice;
    notice = before;
  }
}
/// No system does it for the thread that ends the program.
inline void end_thread_with_the_program() {
  void *newest = threads::value_of(last_notices);
  while (newest != nullptr) {
    threads::set_value(last_notices, nullptr);
    detail::give_last_notices(newest);
    newest = threads::value_of(last_notices);
  }
}
inline void expect_no_error(int error) {
  if (error != 0) {
    detail::raise<system_error>(known_error{static_cast<errc>(error)});
  }
}

} // namespace detail

/// Keeps the lock until this thread ends. After the last of its thread-local
/// variables is gone, it wakes all that wait, and unlocks.
inline void notify_all_at_thread_exit(condition_variable &changed,
                                      unique_lock<mutex> lock) {
  headstart::call_once(detail::last_notices_known, [] {
    detail::expect_no_error(detail::threads::make_key(
        &detail::last_notices, detail::give_last_notices));
    detail::expect_no_error(detail::threads::at_the_end_of_the_program(
        detail::end_thread_with_the_program));
  });
  auto *const before = static_cast<detail::last_notice *>(
      detail::threads::value_of(detail::last_notices));
  const auto *const notice =
      new detail::last_notice{changed, *lock.mutex(), before, false};
  const int error = detail::threads::set_value(detail::last_notices, notice);
  if (error != 0) {
    delete notice;
    detail::expect_no_error(error);
  }
  lock.release();
}
#endif

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

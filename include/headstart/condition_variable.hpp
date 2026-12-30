#ifndef HEADSTART_CONDITION_VARIABLE_HPP
#define HEADSTART_CONDITION_VARIABLE_HPP

#include "mutex.hpp"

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

  /// Unlocks, waits for a notice, and locks again. Says false if none came
  /// before the end.
  template <class Lock, class End>
  constexpr bool wait(Lock &lock, const End &end) {
    if (!is_constant_evaluated()) {
      return real_wait(lock, end);
    }
    if (is_same_v<End, atoms::no_end>) {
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

/// A condition variable for locks that can be used as an `Allowed`, or for all
/// if that is void.
template <class Allowed> class condition_of {
  template <class Lock>
  using allowed = enable_if_t<
      is_same_v<Allowed, void> || is_convertible_v<Lock *, Allowed *>, int>;

public:
  /// Wakes one of the threads that wait.
  constexpr void notify_one() noexcept { room_.notify(false); }
  constexpr void notify_all() noexcept { room_.notify(true); }

  /// Unlocks, waits for a notice, and locks again. It may also return without a
  /// notice, so the caller has to look whether there is what it waits for.
  template <class Lock, allowed<Lock> = 0> constexpr void wait(Lock &lock) {
    room_.wait(lock, atoms::no_end{});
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
    return room_.wait(lock, deadline(longest)) ? cv_status::no_timeout
                                               : cv_status::timeout;
  }
  /// Gives what `ready` says at the end.
  template <class Lock, class Duration, class Ready, allowed<Lock> = 0,
            duration_only<Duration> = 0>
  constexpr bool wait_for(Lock &lock, const Duration &longest, Ready ready) {
    const deadline end(longest);
    while (!ready()) {
      if (!room_.wait(lock, end)) {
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
    return room_.wait(lock, detail::deadline_at(when)) || !detail::is_over(when)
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

private:
  waiting_room room_;
};

} // namespace detail

/// Threads wait here with a unique_lock<mutex>.
class condition_variable : public detail::condition_of<unique_lock<mutex>> {};
/// Threads wait here with any lock that has a lock() and an unlock(). This one
/// isn't slower than the other.
class condition_variable_any : public detail::condition_of<void> {};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

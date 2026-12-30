#ifndef HEADSTART_SHARED_MUTEX_HPP
#define HEADSTART_SHARED_MUTEX_HPP

#include "detail/atomic_wait.hpp"
#include "detail/movable_lock.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Locks that many threads can share while they only read. One that writes has
/// the lock alone.
///
///     hs::shared_mutex door;
///     int read() {
///       const hs::shared_lock guard(door);
///       return number;
///     }

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// It isn't constexpr, so a compiler shows its name.
inline void this_constant_waits_for_a_lock_that_it_has_itself() {}

/// A lock for one writer or for any number of readers, whose number is in the
/// low bits.
///
// ponytail: everybody sleeps at the same place, and all look again when it is
// unlocked. Two places would be better for hundreds of threads.
class shared_word {
  /// A writer has the lock, or it waits until the last reader has gone. No new
  /// reader comes in meanwhile, or a writer might wait for ever.
  static constexpr unsigned closed = 0x40000000;
  /// Somebody may sleep until something changes. Only when it is closed.
  static constexpr unsigned sleepers = 0x20000000;
  static constexpr unsigned readers = sleepers - 1;

public:
  constexpr bool try_lock() noexcept {
    unsigned free = 0;
    return atoms::compare_exchange(
        state_, free, closed, {memory_order::acquire, memory_order::relaxed});
  }
  /// Says false if it can't have the lock before the end.
  template <class End> constexpr bool lock(const End &end) noexcept {
    return try_lock() ||
           (is_constant_evaluated() ? refuse<End>() : wait_and_lock(end));
  }
  // Another thread may end the life of this object as soon as it is free. To
  // wake somebody only takes its address.
  constexpr void unlock() noexcept {
    wake_after(atoms::exchange(state_, 0, memory_order::release));
  }

  constexpr bool try_lock_shared() noexcept {
    unsigned now = atoms::load(state_, memory_order::relaxed);
    while ((now & closed) == 0) {
      if (atoms::compare_exchange(
              state_, now, now + 1,
              {memory_order::acquire, memory_order::relaxed, true})) {
        return true;
      }
    }
    return false;
  }
  template <class End> constexpr bool lock_shared(const End &end) noexcept {
    return try_lock_shared() ||
           (is_constant_evaluated() ? refuse<End>() : wait_and_share(end));
  }
  constexpr void unlock_shared() noexcept {
    const unsigned old =
        atoms::fetch<atoms::change::minus>(state_, 1, memory_order::release);
    // A writer waits for the last reader. The others wait for that writer.
    if ((old & readers) == 1) {
      wake_after(old);
    }
  }

private:
  constexpr void wake_after(unsigned old) noexcept {
    if ((old & sleepers) != 0) {
      system::wake(place(), true);
    }
  }
  template <class End> static constexpr bool refuse() noexcept {
    if (is_same_v<End, atoms::no_end>) {
      this_constant_waits_for_a_lock_that_it_has_itself();
    }
    return false;
  }

  /// Waits until none of these bits is set, or until the end.
  template <class End>
  bool wait_until_gone(unsigned bits, const End &end) noexcept {
    for (int look = 0;; ++look) {
      unsigned now = atoms::real_load(state_, memory_order::acquire);
      if ((now & bits) == 0) {
        return true;
      }
      if (look < atoms::looks) {
        arch::relax();
        continue;
      }
      const long long left = end.left();
      if (left == 0) {
        return false;
      }
      if ((now & sleepers) != 0 ||
          atoms::real_compare_exchange(
              state_, now, now | sleepers,
              {memory_order::relaxed, memory_order::relaxed})) {
        system::wait_while(place(), static_cast<int>(now | sleepers), left);
      }
    }
  }
  template <class End> HEADSTART_COLD bool wait_and_lock(const End &end) {
    unsigned old = closed;
    while ((old & closed) != 0) {
      if (!wait_until_gone(closed, end)) {
        return false;
      }
      old = atoms::real_fetch<atoms::change::bit_or>(state_, closed,
                                                     memory_order::acquire);
    }
    if (wait_until_gone(readers, end)) {
      return true;
    }
    wake_after(atoms::real_fetch<atoms::change::bit_and>(
        state_, ~(closed | sleepers), memory_order::relaxed));
    return false;
  }
  template <class End> HEADSTART_COLD bool wait_and_share(const End &end) {
    while (wait_until_gone(closed, end)) {
      if (try_lock_shared()) {
        return true;
      }
    }
    return false;
  }

  /// Where threads sleep. The system wants an int.
  [[nodiscard]] const int *place() const noexcept {
    return reinterpret_cast<const int *>(&state_);
  }

  unsigned state_ = 0;
};

/// How to lock together with others.
struct lock_together {
  template <class Mutex> static constexpr void lock(Mutex &mutex) {
    mutex.lock_shared();
  }
  template <class Mutex> static constexpr bool try_lock(Mutex &mutex) {
    return mutex.try_lock_shared();
  }
  template <class Mutex, class Duration>
  static constexpr bool try_for(Mutex &mutex, const Duration &longest) {
    return mutex.try_lock_shared_for(longest);
  }
  template <class Mutex, class Moment>
  static constexpr bool try_until(Mutex &mutex, const Moment &when) {
    return mutex.try_lock_shared_until(when);
  }
  template <class Mutex> static constexpr void unlock(Mutex &mutex) {
    mutex.unlock_shared();
  }
};

} // namespace detail

/// A lock that one thread has alone, or that many share.
class shared_mutex {
public:
  constexpr shared_mutex() noexcept = default;
  shared_mutex(const shared_mutex &) = delete;
  shared_mutex &operator=(const shared_mutex &) = delete;

  constexpr void lock() noexcept { word.lock(detail::atoms::no_end{}); }
  constexpr bool try_lock() noexcept { return word.try_lock(); }
  constexpr void unlock() noexcept { word.unlock(); }
  constexpr void lock_shared() noexcept {
    word.lock_shared(detail::atoms::no_end{});
  }
  constexpr bool try_lock_shared() noexcept { return word.try_lock_shared(); }
  constexpr void unlock_shared() noexcept { word.unlock_shared(); }

protected:
  detail::shared_word word;
};

/// The same, but a thread can also wait a while and then give up.
class shared_timed_mutex : public shared_mutex {
public:
  template <class Duration, detail::duration_only<Duration> = 0>
  constexpr bool try_lock_for(const Duration &longest) {
    return word.lock(detail::deadline(longest));
  }
  template <class Moment, detail::moment_only<Moment> = 0>
  constexpr bool try_lock_until(const Moment &when) {
    return detail::try_until(
        when, [&](const detail::deadline &end) { return word.lock(end); });
  }
  template <class Duration, detail::duration_only<Duration> = 0>
  constexpr bool try_lock_shared_for(const Duration &longest) {
    return word.lock_shared(detail::deadline(longest));
  }
  template <class Moment, detail::moment_only<Moment> = 0>
  constexpr bool try_lock_shared_until(const Moment &when) {
    return detail::try_until(when, [&](const detail::deadline &end) {
      return word.lock_shared(end);
    });
  }
};

/// Shares a mutex, and lets it go at the end of its life, if it hasn't before.
/// It can be moved, unlocked and locked again.
template <class Mutex>
class [[nodiscard]] shared_lock
    : public detail::movable_lock<Mutex, detail::lock_together> {
public:
  using detail::movable_lock<Mutex, detail::lock_together>::movable_lock;
};
template <class Mutex, class... How>
shared_lock(Mutex &, How...) -> shared_lock<Mutex>;

template <class Mutex>
constexpr void swap(shared_lock<Mutex> &a, shared_lock<Mutex> &b) noexcept {
  a.swap(b);
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

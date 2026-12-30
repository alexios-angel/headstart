#ifndef HEADSTART_DETAIL_LOCK_WORD_HPP
#define HEADSTART_DETAIL_LOCK_WORD_HPP

#include "atomic_wait.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The two locks that every mutex is made of.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// It isn't constexpr, so a compiler shows its name.
inline void this_constant_locks_what_it_has_locked_already() {}

/// A lock that one thread holds at a time. 0 is free and 1 is locked. 2 is
/// locked as well, but then somebody may sleep until it is free.
class lock_word {
public:
  constexpr bool try_lock() noexcept {
    int free = 0;
    return atoms::compare_exchange(
        state_, free, 1, {memory_order::acquire, memory_order::relaxed});
  }
  /// Says false if it can't have the lock before the end.
  template <class End> constexpr bool lock(const End &end) noexcept {
    if (try_lock()) {
      return true;
    }
    if (!is_constant_evaluated()) {
      return wait_and_lock(end);
    }
    if (is_same_v<End, atoms::no_end>) {
      this_constant_locks_what_it_has_locked_already();
    }
    return false;
  }
  // Another thread may end the life of this object as soon as it is free. To
  // wake somebody only takes its address.
  constexpr void unlock() noexcept {
    if (atoms::exchange(state_, 0, memory_order::release) == 2) {
      system::wake(&state_, false);
    }
  }

private:
  template <class End>
  HEADSTART_COLD bool wait_and_lock(const End &end) noexcept {
    if (end.left() == 0) {
      return false;
    }
    int now = 1;
    for (int look = 0; look < atoms::looks && now != 2; ++look) {
      now = atoms::real_load(state_, memory_order::relaxed);
      if (now == 0 && try_lock()) {
        return true;
      }
      arch::relax();
    }
    while (atoms::real_exchange(state_, 2, memory_order::acquire) != 0) {
      const long long left = end.left();
      if (left == 0) {
        return false;
      }
      system::wait_while(&state_, 2, left);
    }
    return true;
  }

  int state_ = 0;
};

/// Each thread has its own, so its address says which thread it is.
HEADSTART_ONE_PER_PROGRAM inline thread_local char mark_of_this_thread = 0;
/// A number that isn't 0.
constexpr size_t number_of_this_thread() noexcept {
  return is_constant_evaluated()
             ? 1
             : reinterpret_cast<size_t>(&mark_of_this_thread);
}

/// A lock that a thread can lock again while it holds it.
class counting_lock_word {
public:
  constexpr bool try_lock() noexcept {
    return count(is_mine() || word_.try_lock());
  }
  template <class End> constexpr bool lock(const End &end) noexcept {
    return count(is_mine() || word_.lock(end));
  }
  constexpr void unlock() noexcept {
    if (--times_ == 0) {
      atoms::store(owner_, 0, memory_order::relaxed);
      word_.unlock();
    }
  }

private:
  // If another thread is the owner, or was it a moment ago, it can't become
  // this one meanwhile. So the order doesn't matter.
  [[nodiscard]] constexpr bool is_mine() const noexcept {
    return atoms::load(owner_, memory_order::relaxed) ==
           detail::number_of_this_thread();
  }
  constexpr bool count(bool locked) noexcept {
    if (locked) {
      atoms::store(owner_, detail::number_of_this_thread(),
                   memory_order::relaxed);
      ++times_;
    }
    return locked;
  }

  lock_word word_;
  size_t owner_ = 0;
  unsigned times_ = 0;
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

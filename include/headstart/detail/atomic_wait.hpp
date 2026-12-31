#ifndef HEADSTART_DETAIL_ATOMIC_WAIT_HPP
#define HEADSTART_DETAIL_ATOMIC_WAIT_HPP

#include "atomic_operations.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Threads that sleep until an atomic object has another value.
///
/// Systems let a thread sleep at an address with 4 bytes. If the object has as
/// many, that is its own address. All others share 64 counters, and a thread
/// sleeps until its counter changes. Then it looks at the object again.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::atoms {

/// Where threads sleep. Each has a line of the cache for itself.
struct alignas(64) bed {
  int sleepers = 0;
  int changes = 0;
  int unused[14] = {}; // Visual Studio warns of room without a name.
};
HEADSTART_ONE_PER_PROGRAM inline bed beds[64];

/// Whether threads can sleep at an object of this type itself.
template <class T>
inline constexpr bool has_own_bed = lock_free<T> && sizeof(T) == sizeof(int);

/// Wakes one or all threads that sleep at an object. Without any this asks the
/// system for nothing.
template <class T>
void real_notify(const volatile T &place, bool everybody) noexcept {
  const auto *const here =
      static_cast<const volatile void *>(__builtin_addressof(place));
  bed &at = beds[atoms::slot_of(here)];
  // This thread has changed the value and looks at the count now. One that
  // wants to sleep counts itself and looks at the value then. Both have a fence
  // in between, so at least one of them sees what the other one did.
  __atomic_thread_fence(__ATOMIC_SEQ_CST);
  if (__atomic_load_n(&at.sleepers, __ATOMIC_RELAXED) == 0) {
    return;
  }
  if constexpr (has_own_bed<T>) {
    system::wake(static_cast<const int *>(const_cast<const void *>(here)),
                 everybody);
  } else {
    // Others may sleep here for another object, so all have to look.
    __atomic_fetch_add(&at.changes, 1, __ATOMIC_RELEASE);
    system::wake(&at.changes, true);
  }
}

/// Counts a thread that is about to sleep at an object, for real_notify().
class sleeper {
public:
  explicit sleeper(bed &at) noexcept : at_(at) {
    __atomic_fetch_add(&at_.sleepers, 1, __ATOMIC_RELAXED);
    __atomic_thread_fence(__ATOMIC_SEQ_CST); // as in real_notify()
  }
  sleeper(const sleeper &) = delete;
  sleeper &operator=(const sleeper &) = delete;
  ~sleeper() { __atomic_fetch_sub(&at_.sleepers, 1, __ATOMIC_RELAXED); }

private:
  bed &at_;
};

/// The end of a wait that has none. Others say how many nanoseconds are left.
struct no_end {
  // Not constexpr, because Visual Studio warns of a comparison with a constant.
  static long long left() noexcept { return -1; }
  /// Whether it comes by itself. In a constant nobody else can end a wait.
  static constexpr bool comes() noexcept { return false; }
};

/// Sleeps at the object itself while it has the old value, but not longer than
/// until the end. Says whether there is another value. The system compares all
/// its bytes, also those between the members, so it gets them as they are now,
/// and not as they are in the old value.
template <class T, class End>
bool sleep_at_object(const volatile T &place, const T &old, memory_order order,
                     const End &end) noexcept {
  const auto *const here =
      static_cast<const volatile void *>(__builtin_addressof(place));
  while (true) {
    const bits_of<T> now = atoms::load_bits(place, order);
    if (!atoms::same(atoms::from_bytes<T>(&now), old)) {
      return true;
    }
    const long long left = end.left();
    if (left == 0) {
      return false;
    }
    system::wait_while(static_cast<const int *>(const_cast<const void *>(here)),
                       static_cast<int>(now), left);
  }
}
/// The same for the other sizes. A change of the counter is a reason to look.
template <class T, class End>
bool sleep_at_counter(const int &counter, const volatile T &place, const T &old,
                      memory_order order, const End &end) noexcept {
  while (true) {
    const int changes = __atomic_load_n(&counter, __ATOMIC_ACQUIRE);
    if (!atoms::same(atoms::real_load(place, order), old)) {
      return true;
    }
    const long long left = end.left();
    if (left == 0) {
      return false;
    }
    system::wait_while(&counter, changes, left);
  }
}
template <class T, class End>
bool sleep_while_same(const volatile T &place, const T &old, memory_order order,
                      const End &end) noexcept {
  bed &at = beds[atoms::slot_of(
      static_cast<const volatile void *>(__builtin_addressof(place)))];
  const sleeper counted(at);
  if constexpr (has_own_bed<T>) {
    return atoms::sleep_at_object(place, old, order, end);
  } else {
    return atoms::sleep_at_counter(at.changes, place, old, order, end);
  }
}

/// How often a thread looks before it sleeps, with a relax() after each look.
/// That takes about as long as to sleep and be woken.
///
/// It doesn't make way for others in between. On a machine where all processors
/// have something to do, its turn would come again after all of them had their
/// time, and that is some thousand times as long as most waits.
inline constexpr int looks = 32;

template <class T, class End = no_end>
bool real_wait(const volatile T &place, const T &old, memory_order order,
               const End &end = {}) noexcept {
  for (int look = 0; look < looks; ++look) {
    if (!atoms::same(atoms::real_load(place, order), old)) {
      return true;
    }
    arch::relax();
  }
  return atoms::sleep_while_same(place, old, order, end);
}

/// It isn't constexpr, so a compiler shows its name.
inline void nobody_can_change_the_value_that_this_constant_waits_for() {}

template <class T>
constexpr void wait(const T &place, const T &old, memory_order order) noexcept {
  if (!is_constant_evaluated()) {
    atoms::real_wait(place, old, order);
  } else if (atoms::same(place, old)) {
    nobody_can_change_the_value_that_this_constant_waits_for();
  }
}
template <class T>
constexpr void notify(const T &place, bool everybody) noexcept {
  if (!is_constant_evaluated()) {
    atoms::real_notify(place, everybody);
  }
}

} // namespace detail::atoms
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

// unique_lock, which can be moved, unlocked and locked again.
#include "check.hpp"
#include "threads/times.hpp"

#include <headstart/mutex.hpp>

namespace hs = headstart;

namespace {
/// Remembers what was done to it.
struct diary {
  int locks = 0;
  int tries = 0;
  int times = 0;
  int unlocks = 0;
  bool free = true;

  constexpr void lock() { ++locks; }
  constexpr bool try_lock() {
    ++tries;
    return free;
  }
  template <class T> constexpr bool try_lock_for(const T &) {
    ++times;
    return free;
  }
  template <class T> constexpr bool try_lock_until(const T &) {
    times += 10;
    return free;
  }
  constexpr void unlock() { ++unlocks; }
};
} // namespace
using lock = hs::unique_lock<diary>;

CONSTEXPR_20_TEST(unique_lock, has_no_mutex_at_first) {
  const lock none;
  CHECK(none.mutex() == nullptr);
  CHECK(!none.owns_lock());
  CHECK(!none);
}

CONSTEXPR_20_TEST(unique_lock, locks_at_once_or_later) {
  diary door;
  {
    const lock guard(door);
    CHECK(guard.owns_lock() && guard.mutex() == &door);
    CHECK_EQ(door.locks, 1);
  }
  CHECK_EQ(door.unlocks, 1);
  {
    lock guard(door, hs::defer_lock);
    CHECK(!guard && guard.mutex() == &door);
    guard.lock();
    CHECK(static_cast<bool>(guard));
    guard.unlock();
    CHECK(!guard);
  }
  CHECK_EQ(door.locks, 2);
  CHECK_EQ(door.unlocks, 2);
  {
    const lock guard(door, hs::adopt_lock);
  }
  CHECK_EQ(door.locks, 2);
  CHECK_EQ(door.unlocks, 3);
}

CONSTEXPR_20_TEST(unique_lock, tries) {
  diary door;
  {
    const lock guard(door, hs::try_to_lock);
    CHECK(guard.owns_lock());
  }
  CHECK_EQ(door.unlocks, 1);
  door.free = false;
  {
    lock guard(door, hs::try_to_lock);
    CHECK(!guard);
    CHECK(!guard.try_lock());
    CHECK(!guard.try_lock_for(check::milliseconds{1}));
    CHECK(!guard.try_lock_until(check::clock::time_point{1}));
  }
  CHECK_EQ(door.tries, 3);
  CHECK_EQ(door.times, 11);
  CHECK_EQ(door.unlocks, 1);
}

CONSTEXPR_20_TEST(unique_lock, tries_for_a_while) {
  diary door;
  {
    const lock guard(door, check::milliseconds{1});
  }
  CHECK_EQ(door.times, 1);
  {
    const lock guard(door, check::clock::time_point{1});
  }
  CHECK_EQ(door.times, 11);
  CHECK_EQ(door.unlocks, 2);
}

CONSTEXPR_20_TEST(unique_lock, moves) {
  diary a;
  diary b;
  {
    lock first(a);
    lock second(static_cast<lock &&>(first));
    CHECK(!first && first.mutex() == nullptr);
    CHECK(second && second.mutex() == &a);

    lock third(b);
    third = static_cast<lock &&>(second);
    CHECK_EQ(b.unlocks, 1);
    CHECK_EQ(a.unlocks, 0);
    CHECK(third.mutex() == &a && !second);
  }
  CHECK_EQ(a.unlocks, 1);
  CHECK_EQ(b.unlocks, 1);
}

CONSTEXPR_20_TEST(unique_lock, swaps_and_lets_go) {
  diary a;
  diary b;
  lock first(a);
  lock second(b, hs::defer_lock);
  first.swap(second);
  CHECK(first.mutex() == &b && !first);
  CHECK(second.mutex() == &a && second);
  swap(first, second);
  CHECK(first.mutex() == &a && first);

  CHECK(first.release() == &a);
  CHECK(!first && first.mutex() == nullptr);
  CHECK_EQ(a.unlocks, 0);
}

#if HEADSTART_EXCEPTIONS
/// Whether an act throws this error. <mutex> alone is enough to ask.
template <class Act> static bool fails_with(hs::errc error, Act act) {
  try {
    act();
  } catch (const hs::system_error &thrown) {
    return thrown.code() == error;
  }
  return false;
}
TEST(unique_lock, refuses_to_work_without_a_mutex) {
  constexpr auto error = hs::errc::operation_not_permitted;
  lock none;
  CHECK(fails_with(error, [&] { none.lock(); }));
  CHECK(fails_with(error, [&] { static_cast<void>(none.try_lock()); }));
  CHECK(fails_with(error, [&] { none.unlock(); }));
}
TEST(unique_lock, refuses_to_lock_twice) {
  constexpr auto error = hs::errc::resource_deadlock_would_occur;
  constexpr check::milliseconds one{1};
  diary door;
  lock guard(door);
  CHECK(fails_with(error, [&] { guard.lock(); }));
  CHECK(fails_with(error, [&] { static_cast<void>(guard.try_lock_for(one)); }));
  CHECK(fails_with(error, [&] {
    static_cast<void>(guard.try_lock_until(check::clock::now()));
  }));
  guard.unlock();
  CHECK(fails_with(hs::errc::operation_not_permitted, [&] { guard.unlock(); }));
  CHECK_EQ(door.locks, 1);
  CHECK_EQ(door.unlocks, 1);
}
#endif

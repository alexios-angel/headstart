// Locks in a constant, where one thread has everything for itself.
#include "check.hpp"
#include "threads/times.hpp"

#include <headstart/mutex.hpp>

namespace hs = headstart;

template <class Mutex> static constexpr bool locks_and_unlocks() {
  Mutex one;
  one.lock();
  one.unlock();
  const bool free = one.try_lock();
  one.unlock();
  one.lock();
  one.unlock();
  return free;
}
CONSTEXPR_TEST(mutex, every_kind_locks_and_unlocks) {
  CHECK(locks_and_unlocks<hs::mutex>());
  CHECK(locks_and_unlocks<hs::timed_mutex>());
  CHECK(locks_and_unlocks<hs::recursive_mutex>());
  CHECK(locks_and_unlocks<hs::recursive_timed_mutex>());
}

CONSTEXPR_TEST(mutex, try_lock_says_whether_it_is_taken) {
  hs::mutex one;
  CHECK(one.try_lock());
  CHECK(!one.try_lock());
  one.unlock();
  CHECK(one.try_lock());
  one.unlock();
}

template <class Mutex> static constexpr bool counts_how_often() {
  Mutex one;
  one.lock();
  one.lock();
  const bool again = one.try_lock();
  one.unlock();
  one.unlock();
  one.unlock();
  const bool free = one.try_lock();
  one.unlock();
  return again && free;
}
CONSTEXPR_TEST(mutex, a_recursive_one_locks_again) {
  CHECK(counts_how_often<hs::recursive_mutex>());
  CHECK(counts_how_often<hs::recursive_timed_mutex>());
}

// No time passes in a constant, so a try with a time is a try without one.
CONSTEXPR_TEST(mutex, a_try_with_a_time_gives_up) {
  hs::timed_mutex one;
  CHECK(one.try_lock_for(check::milliseconds{5}));
  CHECK(!one.try_lock_for(check::milliseconds{5}));
  CHECK(!one.try_lock_until(check::clock::time_point{5}));
  one.unlock();
  CHECK(one.try_lock_until(check::clock::time_point{5}));
  one.unlock();
}

CONSTEXPR_20_TEST(mutex, lock_guard_unlocks_at_its_end) {
  hs::mutex one;
  {
    const hs::lock_guard guard(one);
    CHECK(!one.try_lock());
  }
  CHECK(one.try_lock());
  {
    const hs::lock_guard<hs::mutex> guard(one, hs::adopt_lock);
  }
  CHECK(one.try_lock());
  one.unlock();
}

CONSTEXPR_20_TEST(mutex, scoped_lock_takes_any_number) {
  hs::mutex a;
  hs::recursive_mutex b;
  hs::timed_mutex c;
  {
    const hs::scoped_lock<> none;
  }
  {
    const hs::scoped_lock guard(a);
    CHECK(!a.try_lock());
  }
  {
    const hs::scoped_lock guard(a, b, c);
    CHECK(!a.try_lock() && !c.try_lock());
  }
  hs::lock(a, b, c);
  {
    const hs::scoped_lock guard(hs::adopt_lock, a, b, c);
  }
  a.lock();
  {
    const hs::scoped_lock guard(hs::adopt_lock, a);
  }
  CHECK(a.try_lock() && b.try_lock() && c.try_lock());
  a.unlock();
  b.unlock();
  c.unlock();
}

CONSTEXPR_20_TEST(mutex, try_lock_tells_which_one_is_taken) {
  hs::mutex a;
  hs::mutex b;
  hs::mutex c;
  CHECK_EQ(hs::try_lock(a, b, c), -1);
  b.unlock();
  CHECK_EQ(hs::try_lock(b, a), 1);
  CHECK_EQ(hs::try_lock(b, a, c), 1);
  CHECK_EQ(hs::try_lock(c, a, b), 0);
  a.unlock();
  CHECK_EQ(hs::try_lock(a, b, c), 2);
  // It has unlocked the ones before.
  CHECK(a.try_lock() && b.try_lock());
}

CONSTEXPR_20_TEST(mutex, call_once_calls_once) {
  hs::once_flag flag;
  int calls = 0;
  for (int i = 1; i <= 3; ++i) {
    hs::call_once(flag, [&](int more) { calls += more; }, i);
  }
  CHECK_EQ(calls, 1);
}

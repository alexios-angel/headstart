// shared_mutex and shared_lock in a constant.
#include "check.hpp"
#include "threads/times.hpp"

#include <headstart/shared_mutex.hpp>

namespace hs = headstart;

template <class Mutex> static constexpr bool readers_or_one_writer() {
  Mutex door;
  door.lock_shared();
  const bool second = door.try_lock_shared();
  const bool writer = door.try_lock();
  door.unlock_shared();
  door.unlock_shared();

  door.lock();
  const bool reader = door.try_lock_shared();
  const bool other = door.try_lock();
  door.unlock();
  const bool free = door.try_lock();
  door.unlock();
  return second && !writer && !reader && !other && free;
}
CONSTEXPR_TEST(shared_mutex, readers_share_and_a_writer_does_not) {
  CHECK(readers_or_one_writer<hs::shared_mutex>());
  CHECK(readers_or_one_writer<hs::shared_timed_mutex>());
}

CONSTEXPR_TEST(shared_mutex, a_try_with_a_time_gives_up) {
  constexpr check::milliseconds one{1};
  constexpr check::clock::time_point past{1};
  hs::shared_timed_mutex door;
  CHECK(door.try_lock_shared_for(one));
  CHECK(door.try_lock_shared_until(past));
  CHECK(!door.try_lock_for(one));
  CHECK(!door.try_lock_until(past));
  door.unlock_shared();
  door.unlock_shared();
  CHECK(door.try_lock_for(one));
  CHECK(!door.try_lock_shared_for(one));
  CHECK(!door.try_lock_shared_until(past));
  door.unlock();
}

CONSTEXPR_20_TEST(shared_lock, shares_until_its_end) {
  hs::shared_timed_mutex door;
  {
    const hs::shared_lock one(door);
    const hs::shared_lock two(door, hs::try_to_lock);
    const hs::shared_lock three(door, check::milliseconds{1});
    const hs::shared_lock four(door, check::clock::time_point{1});
    CHECK(one && two && three && four);
    CHECK(!door.try_lock());
  }
  CHECK(door.try_lock());
  const hs::shared_lock none(door, hs::try_to_lock);
  CHECK(!none);
  door.unlock();
}

CONSTEXPR_20_TEST(shared_lock, moves_and_swaps) {
  using lock = hs::shared_lock<hs::shared_mutex>;
  hs::shared_mutex door;
  hs::shared_mutex other;
  lock one(door);
  lock two(static_cast<lock &&>(one));
  CHECK(!one && two && two.mutex() == &door);
  lock three(other, hs::defer_lock);
  swap(two, three);
  CHECK(two.mutex() == &other && !two && three);
  two.lock();
  two.unlock();
  CHECK(two.try_lock());
  CHECK(three.release() == &door);
  door.unlock_shared();
  CHECK(door.try_lock());
}

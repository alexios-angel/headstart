// Many threads change the same things, and a lock keeps them apart.
#include "check.hpp"
#include "threads/times.hpp"

#include <headstart/mutex.hpp>

namespace hs = headstart;

/// Two numbers that are the same whenever nobody has the lock.
struct pair_of_numbers {
  int first = 0;
  int second = 0;
  bool torn = false;

  void add_one() {
    torn = torn || first != second;
    ++first;
    ++second;
  }
};

/// Threads add to the numbers, each time in a lock that `enter` takes.
template <class Mutex, class Enter>
static bool count_with(int threads, const char *what, Enter enter) {
  Mutex door;
  pair_of_numbers numbers;
  const int rounds = check::times(20000);
  check::together(threads, what, [&](int number) {
    for (int i = 0; i < rounds; ++i) {
      enter(door, number + i, [&] { numbers.add_one(); });
    }
  });
  return !numbers.torn && numbers.first == threads * rounds;
}

TEST(mutex, four_threads_count) {
  const auto guarded = [](auto &door, int, auto act) {
    const hs::lock_guard guard(door);
    act();
  };
  CHECK(count_with<hs::mutex>(4, "a mutex", guarded));
  CHECK(count_with<hs::timed_mutex>(4, "a timed_mutex", guarded));
  CHECK(count_with<hs::recursive_mutex>(4, "a recursive_mutex", guarded));
  CHECK(count_with<hs::recursive_timed_mutex>(4, "a recursive_timed_mutex",
                                              guarded));
}

// With more threads than processors a lock is often held by one that has to
// wait for a processor.
TEST(mutex, thirty_two_threads_count) {
  CHECK(count_with<hs::mutex>(32, "a mutex for 32",
                              [](auto &door, int, auto act) {
                                const hs::scoped_lock guard(door);
                                act();
                              }));
}

template <class Lock> static bool try_in_a_way(Lock &lock, int way) {
  if (way == 0) {
    lock.lock();
    return true;
  }
  return way == 1   ? lock.try_lock()
         : way == 2 ? lock.try_lock_for(check::nanoseconds{500})
                    : lock.try_lock_until(check::clock::in(1));
}
TEST(mutex, threads_count_with_every_way_to_lock) {
  CHECK(count_with<hs::timed_mutex>(
      4, "every way to lock", [](auto &door, int number, auto act) {
        hs::unique_lock guard(door, hs::defer_lock);
        while (!try_in_a_way(guard, number % 4)) {
        }
        act();
      }));
}

TEST(mutex, threads_count_with_a_recursive_one) {
  CHECK(count_with<hs::recursive_mutex>(4, "a recursive_mutex, twice",
                                        [](auto &door, int, auto act) {
                                          const hs::lock_guard outer(door);
                                          const hs::lock_guard inner(door);
                                          act();
                                        }));
}

template <class... Mutexes>
static void add_in_locks(pair_of_numbers &numbers, Mutexes &...doors) {
  const hs::scoped_lock guard(doors...);
  numbers.add_one();
}
// Each thread names the locks in another order.
TEST(mutex, nobody_waits_for_ever_for_several) {
  hs::mutex a;
  hs::timed_mutex b;
  hs::recursive_mutex c;
  pair_of_numbers numbers;
  const int rounds = check::times(10000);
  check::together(3, "three locks in any order", [&](int number) {
    for (int i = 0; i < rounds; ++i) {
      number == 0   ? add_in_locks(numbers, a, b, c)
      : number == 1 ? add_in_locks(numbers, b, c, a)
                    : add_in_locks(numbers, c, b);
    }
  });
  CHECK(!numbers.torn);
  CHECK_EQ(numbers.first, 3 * rounds);
}

TEST(mutex, a_thread_that_waits_does_not_work) {
  hs::timed_mutex door;
  door.lock();
  CHECK(check::sleeps_until(
      "a locked mutex", [&] { door.lock(); }, [&] { door.unlock(); }));
  CHECK(check::sleeps_until(
      "a locked timed_mutex",
      [&] { CHECK(door.try_lock_for(check::hours{1})); },
      [&] { door.unlock(); }));
}

// A thread that sleeps has to be woken, whoever unlocks.
TEST(mutex, a_sleeping_thread_gets_the_lock) {
  hs::mutex door;
  door.lock();
  int entered = 0;
  check::together(4, "a mutex that is unlocked late", [&](int number) {
    if (number == 0) {
      usleep(30000);
      door.unlock();
      return;
    }
    const hs::lock_guard guard(door);
    ++entered;
  });
  CHECK_EQ(entered, 3);
}

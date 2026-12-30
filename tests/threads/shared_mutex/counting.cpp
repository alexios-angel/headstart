// Writers change something, and readers never see it half done.
#include "check.hpp"
#include "threads/times.hpp"

#include <headstart/mutex.hpp>
#include <headstart/shared_mutex.hpp>

namespace hs = headstart;

template <class Mutex> struct book {
  Mutex door;
  int first = 0;
  int second = 0;
  int torn = 0;

  void write() {
    const hs::unique_lock guard(door);
    ++first;
    ++second;
  }
  void read() {
    const hs::shared_lock guard(door);
    check::count_if(torn, first != second);
  }
};

template <class Mutex>
static bool work_together(int writers, int readers, const char *what) {
  book<Mutex> one;
  const int rounds = check::times(10000);
  check::together(writers + readers, what, [&](int number) {
    for (int i = 0; i < rounds; ++i) {
      number < writers ? one.write() : one.read();
    }
  });
  return one.torn == 0 && one.first == writers * rounds;
}
TEST(shared_mutex, writers_and_readers) {
  CHECK(work_together<hs::shared_mutex>(1, 3, "one writer and three readers"));
  CHECK(work_together<hs::shared_mutex>(3, 1, "three writers and one reader"));
  CHECK(work_together<hs::shared_timed_mutex>(8, 8, "eight of each"));
}

// All readers are inside at the same time, or this would never end.
TEST(shared_mutex, readers_are_inside_together) {
  hs::shared_mutex door;
  int inside = 0;
  check::together(4, "four readers at once", [&](int) {
    const hs::shared_lock guard(door);
    __atomic_fetch_add(&inside, 1, __ATOMIC_RELAXED);
    check::until(
        [&] { return __atomic_load_n(&inside, __ATOMIC_RELAXED) == 4; });
  });
  CHECK_EQ(inside, 4);
}

// The lock is always shared by somebody, but no new reader gets in while a
// writer waits.
TEST(shared_mutex, a_writer_gets_its_turn) {
  hs::shared_mutex door;
  bool written = false;
  check::together(4, "a writer among readers", [&](int number) {
    if (number == 0) {
      usleep(10000);
      const hs::unique_lock guard(door);
      __atomic_store_n(&written, true, __ATOMIC_RELAXED);
      return;
    }
    while (!__atomic_load_n(&written, __ATOMIC_RELAXED)) {
      const hs::shared_lock guard(door);
      usleep(200);
    }
  });
  CHECK(written);
}

/// Whether a reader would have to wait now.
static bool refuses_readers(hs::shared_mutex &door) {
  const hs::shared_lock guard(door, hs::try_to_lock);
  return !guard.owns_lock();
}
TEST(shared_mutex, lets_no_reader_in_while_a_writer_waits) {
  hs::shared_mutex door;
  door.lock_shared();
  check::together(2, "a reader who sees that a writer waits", [&](int number) {
    if (number == 0) {
      const hs::unique_lock guard(door);
      return;
    }
    check::until([&] { return refuses_readers(door); });
    door.unlock_shared(); // Now the writer gets it.
  });
  CHECK(door.try_lock());
  door.unlock();
}

// Sleeping readers and writers are woken, whoever unlocks.
TEST(shared_mutex, sleepers_wake_up) {
  hs::shared_mutex door;
  int inside = 0;
  check::together(6, "a shared_mutex that is unlocked late", [&](int number) {
    if (number == 0) {
      door.lock_shared();
      usleep(50000);
      door.unlock_shared();
      return;
    }
    usleep(10000);
    if (number % 2 == 0) {
      const hs::unique_lock guard(door);
      usleep(5000);
      __atomic_fetch_add(&inside, 1, __ATOMIC_RELAXED);
    } else {
      const hs::shared_lock guard(door);
      usleep(5000);
      __atomic_fetch_add(&inside, 1, __ATOMIC_RELAXED);
    }
  });
  CHECK_EQ(inside, 5);
}

TEST(shared_mutex, a_thread_that_waits_does_not_work) {
  hs::shared_mutex door;
  door.lock();
  CHECK(check::sleeps_until(
      "a reader at a locked shared_mutex", [&] { door.lock_shared(); },
      [&] { door.unlock(); }));
  CHECK(check::sleeps_until(
      "a writer at a shared one", [&] { door.lock(); },
      [&] { door.unlock_shared(); }));
}

// A writer that gives up opens the lock for readers again, and wakes them.
TEST(shared_timed_mutex, a_writer_that_gives_up_leaves_it_open) {
  hs::shared_timed_mutex door;
  bool locked = true;
  bool shared = false;
  double took = 0;
  door.lock_shared();
  check::together(2, "a writer that gives up", [&](int number) {
    if (number == 0) {
      locked = door.try_lock_for(check::milliseconds{40});
    } else {
      usleep(20000);
      const double begin = check::seconds();
      const hs::shared_lock guard(door, check::milliseconds{5000});
      took = check::seconds() - begin;
      shared = guard.owns_lock();
    }
  });
  door.unlock_shared();
  CHECK(!locked);
  CHECK(shared && took < 4);
}

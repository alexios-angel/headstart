// Threads that take things and give them back.
#include "check.hpp"
#include "threads/times.hpp"

#include <headstart/semaphore.hpp>

namespace hs = headstart;

TEST(semaphore, two_threads_take_turns) {
  hs::binary_semaphore turns[2] = {hs::binary_semaphore(1),
                                   hs::binary_semaphore(0)};
  int count = 0;
  const int rounds = check::times(20000);
  check::together(2, "two binary_semaphores", [&](int number) {
    for (int i = 0; i < rounds; ++i) {
      turns[number].acquire();
      ++count;
      turns[1 - number].release();
    }
  });
  CHECK_EQ(count, 2 * rounds);
}

/// Its count is as large as an address.
using large_semaphore =
    hs::counting_semaphore<static_cast<hs::ptrdiff_t>(~hs::size_t{0} >> 1)>;

/// Takes one thing, at once or in many short tries.
template <class Semaphore> static void take(Semaphore &places, bool patient) {
  if (patient) {
    places.acquire();
    return;
  }
  while (!places.try_acquire_for(check::nanoseconds{300})) {
  }
}
/// Never more than two threads are inside.
template <class Semaphore> static void let_two_in(const char *what) {
  Semaphore places(2);
  int inside = 0;
  int too_many = 0;
  int entered = 0;
  const int rounds = check::times(5000);
  check::together(6, what, [&](int number) {
    for (int i = 0; i < rounds; ++i) {
      take(places, (number + i) % 3 != 0);
      const int now = __atomic_add_fetch(&inside, 1, __ATOMIC_RELAXED);
      check::count_if(too_many, now > 2);
      check::count_if(entered, true);
      __atomic_fetch_sub(&inside, 1, __ATOMIC_RELAXED);
      places.release();
    }
  });
  CHECK_EQ(too_many, 0);
  CHECK_EQ(entered, 6 * rounds);
}
TEST(semaphore, never_lets_in_more_than_it_has) {
  let_two_in<hs::counting_semaphore<2>>("places for two");
  let_two_in<large_semaphore>("places with 8 bytes");
}

template <class Semaphore> static void wake_four(const char *what) {
  Semaphore none(0);
  int awake = 0;
  check::together(5, what, [&](int number) {
    if (number != 0) {
      none.acquire();
      check::count_if(awake, true);
      return;
    }
    usleep(20000);
    none.release(3);
    usleep(5000);
    none.release();
  });
  CHECK_EQ(awake, 4);
  CHECK(!none.try_acquire());
}
TEST(semaphore, wakes_as_many_as_it_releases) {
  wake_four<hs::counting_semaphore<>>("release(3) and release()");
  wake_four<large_semaphore>("the same with 8 bytes");
}

TEST(semaphore, a_thread_that_waits_does_not_work) {
  hs::binary_semaphore none(0);
  CHECK(check::sleeps_until(
      "a semaphore that is released late", [&] { none.acquire(); },
      [&] { none.release(); }));
}

TEST(semaphore, gives_up_in_time) {
  hs::binary_semaphore none(0);
  double begin = check::seconds();
  CHECK(!none.try_acquire_for(check::milliseconds{20}));
  CHECK(check::lasted(check::seconds() - begin, 0.02));
  begin = check::seconds();
  CHECK(!none.try_acquire_until(check::clock::in(20)));
  CHECK(check::lasted(check::seconds() - begin, 0.0199));
}

/// The thread that waits ends the life of the semaphore.
static void delete_a_semaphore() {
  auto *const done = new hs::binary_semaphore(0);
  check::together(2, "a semaphore that ends", [&](int number) {
    if (number == 0) {
      done->release();
    } else {
      done->acquire();
      delete done;
    }
  });
}
TEST(semaphore, may_end_after_the_last_release) {
  for (int round = check::times(200); round != 0; --round) {
    delete_a_semaphore();
  }
}

// Threads that wait for a notice only for a while.
#include "threads/times.hpp"
#include "check.hpp"

#include <headstart/condition_variable.hpp>

namespace hs = headstart;

/// How long an act takes, in seconds.
template <class Act> static double duration_of(Act act) {
  const double begin = check::seconds();
  act();
  return check::seconds() - begin;
}

TEST(condition_variable, gives_up_in_time) {
  hs::mutex door;
  hs::unique_lock guard(door);
  hs::condition_variable never;
  auto status = hs::cv_status::no_timeout;
  double took = duration_of(
      [&] { status = never.wait_for(guard, check::milliseconds{20}); });
  CHECK(!check::has_system || status == hs::cv_status::timeout);
  CHECK(guard.owns_lock());
  CHECK(check::lasted(took, 0.02));

  took = duration_of([&] {
    const auto end = check::clock::in(20);
    while (never.wait_until(guard, end) != hs::cv_status::timeout) {
    }
  });
  CHECK(check::lasted(took, 0.0199));

  int looks = 0;
  took = duration_of([&] {
    CHECK(!never.wait_for(guard, check::milliseconds{20}, [&] {
      ++looks;
      return false;
    }));
  });
  CHECK(!check::has_system || looks == 2);
  CHECK(check::lasted(took, 0.02));
  CHECK(!never.wait_until(guard, check::clock::in(20), [] { return false; }));
}

/// A notice that comes long before the end, and four ways to wait for it.
struct notice {
  hs::mutex door;
  hs::condition_variable changed;
  bool ready = false;

  void send() {
    const hs::lock_guard guard(door);
    ready = true;
    changed.notify_all();
  }
  bool comes(int way) {
    const auto look = [&] { return ready; };
    const auto late = check::clock::in(20000);
    hs::unique_lock guard(door);
    if (way < 3) {
      return way == 1 ? changed.wait_for(guard, check::hours{1}, look)
                      : changed.wait_until(guard, late, look);
    }
    bool told = true;
    while (!ready && told) {
      // clang calls both functions here if a constant could call both.
      told = (way == 3 ? changed.wait_for(guard, check::hours{1})
                       : changed.wait_until(guard, late)) ==
             hs::cv_status::no_timeout;
    }
    return told;
  }
};
TEST(condition_variable, a_notice_ends_a_long_wait) {
  notice one;
  int good = 0;
  check::together(5, "a long wait with an end", [&](int number) {
    if (number == 0) {
      usleep(20000);
      one.send();
    } else {
      check::count_if(good, one.comes(number));
    }
  });
  CHECK_EQ(good, 4);
}

TEST(condition_variable, notices_do_not_make_a_wait_longer) {
  hs::mutex door;
  hs::condition_variable changed;
  bool done = false;
  check::together(2, "a short wait with many notices", [&](int number) {
    if (number == 0) {
      hs::unique_lock guard(door);
      static_cast<void>(changed.wait_for(guard, check::milliseconds{20},
                                         [] { return false; }));
      __atomic_store_n(&done, true, __ATOMIC_RELAXED);
      return;
    }
    while (!__atomic_load_n(&done, __ATOMIC_RELAXED)) {
      changed.notify_all();
      usleep(1000);
    }
  });
  CHECK(done);
}

TEST(condition_variable, a_thread_that_waits_does_not_work) {
  hs::mutex door;
  hs::condition_variable changed;
  bool ready = false;
  CHECK(check::sleeps_until(
      "a notice after a while",
      [&] {
        hs::unique_lock guard(door);
        changed.wait(guard, [&] { return ready; });
      },
      [&] {
        const hs::lock_guard guard(door);
        ready = true;
        changed.notify_one();
      }));
}

// Somebody sets the clock back while a thread waits for a moment on it. At the
// end of the wait that moment isn't there yet, so it is no timeout.
TEST(condition_variable, looks_at_the_clock_of_the_moment) {
  hs::mutex door;
  hs::unique_lock guard(door);
  hs::condition_variable never;
  const auto end = check::clock::in(30);
  check::clock::set_after_a_look(-3600000);
  CHECK(never.wait_until(guard, end) == hs::cv_status::no_timeout);
  check::clock::put_forward = 0;
  while (never.wait_until(guard, end) != hs::cv_status::timeout) {
  }
  CHECK(!(check::clock::now() < end));
}

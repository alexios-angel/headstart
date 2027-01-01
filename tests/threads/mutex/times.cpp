// Threads that wait for a lock only for a while.
#include "threads/times.hpp"
#include "check.hpp"

#include <headstart/mutex.hpp>

namespace hs = headstart;

/// How many seconds a try takes that fails.
template <class Try> static double failed_try(Try try_it) {
  const double begin = check::seconds();
  const bool locked = try_it();
  return locked ? -1 : check::seconds() - begin;
}

template <class Mutex> static void give_up_in_time() {
  Mutex door;
  door.lock();
  check::together(1, "a lock with a time", [&](int) {
    const double one =
        failed_try([&] { return door.try_lock_for(check::milliseconds{20}); });
    CHECK(check::lasted(one, 0.02));
    const double other =
        failed_try([&] { return door.try_lock_until(check::clock::in(20)); });
    CHECK(check::lasted(other, 0.0199));
    CHECK(!door.try_lock_for(check::milliseconds{0}));
    CHECK(!door.try_lock_until(check::clock::in(-5)));
    CHECK(!door.try_lock_for(check::seconds_in_parts{-1e300}));
  });
  door.unlock();
}
TEST(timed_mutex, gives_up_in_time) {
  give_up_in_time<hs::timed_mutex>();
  give_up_in_time<hs::recursive_timed_mutex>();
}

/// Whether it gets a lock that is unlocked while it sleeps.
template <class Try> static bool gets_it(Try try_it) {
  hs::timed_mutex door;
  bool locked = false;
  door.lock();
  const bool slept = check::sleeps_until(
      "a lock with a long time", [&] { locked = try_it(door); },
      [&] { door.unlock(); });
  return slept && locked;
}
TEST(timed_mutex, gets_a_lock_that_becomes_free) {
  CHECK(gets_it([](auto &door) {
    return door.try_lock_for(check::seconds_in_parts{20.5});
  }));
  CHECK(gets_it(
      [](auto &door) { return door.try_lock_until(check::clock::in(20000)); }));
  // Longer than any number of nanoseconds, in both kinds of numbers.
  CHECK(gets_it([](auto &door) {
    return door.try_lock_for(check::seconds_in_parts{1e300});
  }));
  CHECK(gets_it([](auto &door) {
    return door.try_lock_for(check::hours{0x7fffffffffffffff});
  }));
}

// Somebody sets the clock back while a thread waits for a moment on it, so the
// thread has to wait again.
TEST(timed_mutex, looks_at_the_clock_of_the_moment) {
  hs::timed_mutex door;
  door.lock();
  double took = 0;
  check::together(1, "a clock that is set back", [&](int) {
    took = failed_try([&] {
      const auto end = check::clock::in(30);
      check::clock::set_after_a_look(-40);
      return door.try_lock_until(end);
    });
  });
  CHECK(took >= 0.0699);
  check::clock::put_forward = 0;
}

namespace dt = headstart::detail;
// From the first moment of a clock until now it can be more nanoseconds than
// their number can say. The difference would be a wait of centuries then. This
// only runs, because no clock runs in a constant.
TEST(timed_mutex, no_wait_for_what_is_long_over) {
  const check::clock::time_point first{-0x7fffffffffffffff - 1};
  CHECK_EQ(dt::deadline_at(first).left(), 0LL);
}
CONSTEXPR_TEST(timed_mutex, no_wait_is_shorter_than_it_says) {
  CHECK_EQ(dt::nanoseconds_of(check::milliseconds{3}), 3000000LL);
  CHECK_EQ(dt::nanoseconds_of(check::milliseconds{-3}), 0LL);
  CHECK_EQ(dt::nanoseconds_of(check::seconds_in_parts{1e-10}), 1LL);
  CHECK_EQ(dt::nanoseconds_of(check::seconds_in_parts{1.5}), 1500000000LL);
  using tenths = check::duration<long long, 1, 10000000000>;
  CHECK_EQ(dt::nanoseconds_of(tenths{10}), 1LL);
  CHECK_EQ(dt::nanoseconds_of(tenths{11}), 2LL);
  CHECK_EQ(dt::nanoseconds_of(check::duration<long long, 1, 3>{1}),
           333333334LL);
  CHECK_EQ(dt::nanoseconds_of(check::hours{0x7fffffffffffffff}),
           0x7fffffffffffffffLL);
  CHECK_EQ(dt::nanoseconds_of(check::nanoseconds{0x7000000000000001}),
           0x7000000000000001LL);
}

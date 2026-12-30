// One thread waits, and another one wakes it. No constant has two threads.
#include "check.hpp"

#include <headstart/detail/target.hpp>

#ifdef HEADSTART_KNOWS_SYSTEM
#include "threads/together.hpp"

namespace sys = headstart::detail::system;

constexpr long long second = 1000000000;

/// Waits at a place that nobody else knows, until the time is over.
static void sleep_for(long long nanoseconds) {
  const int value = 3;
  while (sys::wait_while(&value, 3, nanoseconds)) {
  }
}

TEST(system, wait_while_ends_at_once_with_another_value) {
  const int value = 3;
  CHECK(sys::wait_while(&value, 4, 60 * second));
}

TEST(system, wait_while_ends_when_its_time_is_over) {
  const long long begin = sys::time_now(true);
  sleep_for(20000000);
  CHECK(sys::time_now(true) - begin >= 20000000);
}

TEST(system, wake_wakes_everybody) {
  int value = 0;
  check::together(4, "wake(place, true)", [&](int number) {
    if (number == 0) {
      sleep_for(20000000);
      __atomic_store_n(&value, 1, __ATOMIC_RELEASE);
      sys::wake(&value, true);
    }
    while (__atomic_load_n(&value, __ATOMIC_ACQUIRE) == 0) {
      sys::wait_while(&value, 0, -1);
    }
  });
}

static void wait_for(const int &turn, int round) {
  int now = __atomic_load_n(&turn, __ATOMIC_ACQUIRE);
  while (now != round) {
    sys::wait_while(&turn, now, -1);
    now = __atomic_load_n(&turn, __ATOMIC_ACQUIRE);
  }
}

// Two threads take turns. Each wakes only one, and there is only one to wake.
static void take_turns() {
  int turn = 0;
  check::together(2, "wake(place, false)", [&](int number) {
    for (int round = number; round < 200; round += 2) {
      wait_for(turn, round);
      __atomic_store_n(&turn, round + 1, __ATOMIC_RELEASE);
      sys::wake(&turn, false);
    }
  });
  CHECK_EQ(turn, 200);
}
TEST(system, wake_wakes_one) { check::again(50, take_turns); }
#endif

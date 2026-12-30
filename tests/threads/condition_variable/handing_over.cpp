// Threads that send each other notices.
#include "check.hpp"
#include "threads/times.hpp"

#include <headstart/condition_variable.hpp>
#include <headstart/shared_mutex.hpp>

namespace hs = headstart;

/// Two threads take turns, and each tells the other one when it is done.
template <class Condition, class Mutex>
static void take_turns(const char *what) {
  Mutex door;
  Condition changed;
  int turn = 0;
  int count = 0;
  check::together(2, what, [&](int number) {
    for (int i = 0; i < 100; ++i) {
      hs::unique_lock guard(door);
      changed.wait(guard, [&] { return turn == number; });
      ++count;
      turn = 1 - number;
      guard.unlock();
      changed.notify_one();
    }
  });
  CHECK_EQ(count, 200);
}
TEST(condition_variable, two_threads_take_turns) {
  check::again(200, [] {
    take_turns<hs::condition_variable, hs::mutex>("a condition_variable");
    take_turns<hs::condition_variable_any, hs::timed_mutex>(
        "a condition_variable_any");
  });
}

#ifdef HEADSTART_KNOWS_SYSTEM // else no thread can sleep
TEST(condition_variable, two_threads_take_turns_in_a_crowd) {
  hs::mutex door;
  hs::condition_variable changed;
  int turn = 0;
  CHECK(check::take_turns_in_a_crowd("a notice in a crowd", [&](int me) {
    hs::unique_lock guard(door);
    changed.wait(guard, [&] { return turn == me; });
    turn = 1 - me;
    changed.notify_one();
  }));
}
#endif

/// A queue with few places: some threads fill it, others empty it. Each waits
/// for another thing, but nobody knows who is woken.
struct queue {
  hs::mutex door;
  hs::condition_variable not_full;
  hs::condition_variable not_empty;
  int items = 0;
  long long sum = 0;

  void put() {
    hs::unique_lock guard(door);
    not_full.wait(guard, [&] { return items < 3; });
    ++items;
    not_empty.notify_one();
  }
  void take() {
    hs::unique_lock guard(door);
    not_empty.wait(guard, [&] { return items > 0; });
    --items;
    ++sum;
    not_full.notify_one();
  }
};
static void fill_and_empty_a_queue() {
  queue one;
  check::together(8, "a queue of four and four threads", [&](int number) {
    for (int i = 0; i < 100; ++i) {
      number % 2 == 0 ? one.put() : one.take();
    }
  });
  CHECK_EQ(one.items, 0);
  CHECK_EQ(one.sum, 400);
}
TEST(condition_variable, a_queue_with_three_places) {
  check::again(100, fill_and_empty_a_queue);
}

/// Lets four threads fall asleep. `act` has to wake them all.
template <class Act> static int wake_four(const char *what, Act act) {
  hs::mutex door;
  hs::condition_variable changed;
  bool ready = false;
  int awake = 0;
  check::together(5, what, [&](int number) {
    if (number != 0) {
      hs::unique_lock guard(door);
      changed.wait(guard, [&] { return ready; });
      ++awake;
      return;
    }
    usleep(20000);
    {
      const hs::lock_guard guard(door);
      ready = true;
    }
    act(changed);
  });
  return awake;
}
TEST(condition_variable, one_notice_for_all_or_one_for_each) {
  CHECK_EQ(wake_four("notify_all", [](auto &c) { c.notify_all(); }), 4);
  CHECK_EQ(wake_four("four times notify_one",
                     [](auto &c) {
                       for (int i = 0; i < 4; ++i) {
                         c.notify_one();
                       }
                     }),
           4);
}

// The system wakes one thread for a notice, but maybe one that came after it.
// If that one slept on, the notice would be lost. So it has to go, and here the
// system wakes it without any notice.
TEST(condition_variable, every_wake_counts) {
  hs::mutex door;
  hs::condition_variable changed;
  int awake = 0;
  check::together(2, "a condition variable without a notice", [&](int number) {
    if (number == 0) {
      hs::unique_lock guard(door);
      changed.wait(guard);
      check::count_if(awake, true);
      return;
    }
    while (__atomic_load_n(&awake, __ATOMIC_RELAXED) == 0) {
      usleep(100);
      hs::detail::system::wake(reinterpret_cast<const int *>(&changed), false);
    }
  });
  CHECK_EQ(awake, 1);
}

// Readers can wait with a shared_lock.
TEST(condition_variable_any, waits_with_a_shared_lock) {
  hs::shared_mutex door;
  hs::condition_variable_any changed;
  int number = 0;
  int seen = 0;
  check::together(3, "a condition_variable_any with readers", [&](int me) {
    if (me != 0) {
      hs::shared_lock guard(door);
      changed.wait(guard, [&] { return number == 5; });
      __atomic_fetch_add(&seen, number, __ATOMIC_RELAXED);
      return;
    }
    usleep(20000);
    const hs::unique_lock guard(door);
    number = 5;
    changed.notify_all();
  });
  CHECK_EQ(seen, 10);
}

/// Reads a number that a mutex guards.
static int read(hs::mutex &door, const int &number) {
  const hs::unique_lock guard(door);
  return number;
}
// All have been told, so the condition variable may go, although some of them
// haven't left it yet.
static void delete_a_condition_variable() {
  hs::mutex door;
  auto *const changed = new hs::condition_variable;
  int state = 0;
  check::together(3, "a condition variable that ends", [&](int number) {
    if (number != 0) {
      hs::unique_lock guard(door);
      ++state;
      changed->wait(guard, [&] { return state == 3; });
      return;
    }
    check::until([&] { return read(door, state) == 2; });
    {
      const hs::unique_lock guard(door);
      state = 3;
      changed->notify_all();
    }
    delete changed;
  });
}
TEST(condition_variable, may_end_right_after_the_notice) {
  check::again(200, delete_a_condition_variable);
}

// Threads that wait for a value, and others that wake them.
#include "check.hpp"
#include "threads/together.hpp"

#include <cstring>

#include <headstart/atomic.hpp>

namespace hs = headstart;

namespace {

/// Two threads change a value in turns, and each waits for the other one. They
/// also count together without atomics, which is a mistake if both do it at the
/// same time.
template <class T> void take_turns(T first, T second, const char *what) {
  hs::atomic<T> turn{first};
  int count = 0;
  check::together(2, what, [&](int number) {
    const T other = number == 0 ? second : first;
    for (int i = 0; i < 100; ++i) {
      turn.wait(other, hs::memory_order_acquire);
      ++count;
      turn.store(other, hs::memory_order_release);
      turn.notify_one();
    }
  });
  CHECK_EQ(count, 200);
}
struct two {
  long long a, b;
};
struct large {
  int numbers[9];
};
struct with_padding {
  char letter;
  short number;
};

/// Lets some threads wait, and calls `act` when they sleep.
template <class Wait, class Act>
void when_they_sleep(int count, const char *what, Wait wait, Act act) {
  hs::atomic<int> ready{0};
  check::together(count + 1, what, [&](int number) {
    if (number != count) {
      ++ready;
      wait(number);
      return;
    }
    check::until([&] { return ready == count; });
    usleep(20000);
    act();
  });
}

} // namespace

static void take_turns_with_every_size() {
  take_turns<bool>(true, false, "atomic<bool>::wait");
  take_turns<short>(1, 2, "atomic<short>::wait");
  take_turns<int>(1, 2, "atomic<int>::wait");
  take_turns<long long>(1, 1LL << 40, "atomic<long long>::wait");
  take_turns<float>(1, 2, "atomic<float>::wait");
  take_turns<double>(1, 2, "atomic<double>::wait");
  // Without it a compiler can't tell the byte behind the letter from others.
  if (hs::detail::atoms::has_padding<with_padding>) {
    take_turns<with_padding>({'a', 1}, {'a', 2}, "wait with padding");
  }
  take_turns<two>({1, 1}, {1, 2}, "wait with 16 bytes");
  take_turns<large>({{1}}, {{2}}, "wait with 36 bytes");
}
TEST(atomic, wait_with_every_size) {
  check::again(20, take_turns_with_every_size);
}

static void take_turns_through_an_atomic_ref() {
  int turn = 0;
  check::together(2, "atomic_ref<int>::wait", [&](int number) {
    const hs::atomic_ref<int> mine(turn);
    for (int i = 0; i < 100; ++i) {
      mine.wait(1 - number);
      mine.store(1 - number);
      mine.notify_all();
    }
  });
  CHECK_EQ(turn, 0);
}
TEST(atomic, wait_through_an_atomic_ref) {
  check::again(20, take_turns_through_an_atomic_ref);
}

static void take_turns_with_flags() {
  hs::atomic_flag flags[2];
  check::together(2, "atomic_flag::wait", [&](int number) {
    for (int i = 0; i < 100; ++i) {
      flags[number].test_and_set();
      flags[number].notify_one();
      flags[1 - number].wait(false);
      flags[1 - number].clear();
      flags[1 - number].notify_one();
      flags[number].wait(true);
    }
  });
  CHECK(!flags[0].test() && !flags[1].test());
}
TEST(atomic, wait_for_a_flag) { check::again(20, take_turns_with_flags); }

#ifdef HEADSTART_KNOWS_SYSTEM // else no thread can sleep
TEST(atomic, wait_in_a_crowd) {
  hs::atomic<int> turn{0};
  CHECK(
      check::take_turns_in_a_crowd("atomic<int>::wait in a crowd", [&](int me) {
        turn.wait(1 - me);
        turn.store(1 - me);
        turn.notify_one();
      }));
}
#endif

/// One thread sleeps, and another one wakes it, again and again.
template <class T> struct meeting {
  hs::atomic<T> value{0};
  hs::atomic<int> seen{0};

  void sleep(int round) {
    value.wait(static_cast<T>(round), hs::memory_order_relaxed);
    seen.store(round + 1, hs::memory_order_release);
  }
  /// It comes a little later each time, up to four times as long as a thread
  /// looks before it sleeps. So it often comes just when the other one goes to
  /// sleep.
  ///
  /// The first notify_one() fetches the number of those who sleep. So the
  /// second one reads that at once, while the processor still works on the
  /// store before it, unless a fence is in between.
  void wake(int round) {
    check::until([&] { return seen.load(hs::memory_order_acquire) == round; });
    for (int looks = round % (4 * hs::detail::atoms::looks); looks != 0;
         --looks) {
      hs::detail::arch::relax();
    }
    value.notify_one();
    value.store(static_cast<T>(round + 1), hs::memory_order_relaxed);
    value.notify_one();
  }
};
template <class T> static void meet_when_one_falls_asleep(const char *what) {
  meeting<T> both;
  check::meet(what, [&](int number, int round) {
    number == 0 ? both.sleep(round) : both.wake(round);
  });
}
/// It takes a while to compare two of them, so a wake comes more often between
/// the look at the value and the sleep.
struct slow {
  slow(int number) {
    numbers[0] = number;
    numbers[511] = number;
  }
  int numbers[512]{};
};
TEST(atomic, nobody_sleeps_through_a_wake) {
  meet_when_one_falls_asleep<int>("a wake while a thread falls asleep");
  meet_when_one_falls_asleep<long long>("the same with 8 bytes");
  meet_when_one_falls_asleep<slow>("the same with 2048 bytes");
}

template <class T> static void wake_everybody(const char *what) {
  hs::atomic<T> value{0};
  when_they_sleep(
      4, what, [&](int) { value.wait(0); },
      [&] {
        value.store(1);
        value.notify_all();
      });
}
TEST(atomic, notify_all_wakes_everybody) {
  wake_everybody<int>("atomic<int>::notify_all");
  wake_everybody<char>("atomic<char>::notify_all");
}

TEST(atomic, each_notify_one_wakes_another_thread) {
  hs::atomic<int> value{0};
  when_they_sleep(
      4, "atomic<int>::notify_one", [&](int) { value.wait(0); },
      [&] {
        value.store(1);
        for (int i = 0; i < 4; ++i) {
          value.notify_one();
        }
      });
}

// Objects that aren't an int share the places where threads sleep. The thread
// that sleeps there first is the one that nobody means.
TEST(atomic, a_wake_reaches_the_right_one_of_two_objects) {
  static hs::atomic<long long> values[1024];
  int other = 1;
  while (hs::detail::atoms::slot_of(&values[other]) !=
         hs::detail::atoms::slot_of(&values[0])) {
    ++other;
  }
  hs::atomic<int> awake{0};
  when_they_sleep(
      2, "two objects at one place",
      [&](int number) {
        usleep(number == 0 ? 0 : 5000);
        values[number == 0 ? 0 : other].wait(0);
        ++awake;
        awake.notify_one();
      },
      [&] {
        values[other].store(1);
        values[other].notify_one();
        awake.wait(0);
        values[0].store(1);
        values[0].notify_one();
      });
}

TEST(atomic, a_wake_without_another_value_is_no_reason_to_go_on) {
  hs::atomic<int> value{0};
  hs::atomic<bool> went_on{false};
  bool too_early = true;
  when_they_sleep(
      1, "a value after a wake without one",
      [&](int) {
        value.wait(0);
        went_on = true;
      },
      [&] {
        value.notify_one();
        usleep(20000);
        too_early = went_on;
        value = 1;
        value.notify_one();
      });
  CHECK(!too_early);
}

#ifdef HEADSTART_KNOWS_SYSTEM
/// How many seconds a thread has worked while it waited for a value.
template <class Value, class T>
static double work_while_waiting(Value &value, const T &old, const T &next) {
  double worked = 1;
  when_they_sleep(
      1, "a value, without work",
      [&](int) {
        timespec begin{};
        timespec end{};
        clock_gettime(CLOCK_THREAD_CPUTIME_ID, &begin);
        value.wait(old);
        clock_gettime(CLOCK_THREAD_CPUTIME_ID, &end);
        worked = static_cast<double>(end.tv_sec - begin.tv_sec) +
                 static_cast<double>(end.tv_nsec - begin.tv_nsec) * 1e-9;
      },
      [&] {
        usleep(30000);
        value.store(next);
        value.notify_all();
      });
  return worked;
}
template <class T> static bool sleeps_until(T old, T next) {
  hs::atomic<T> value{old};
  return work_while_waiting(value, old, next) < 0.02;
}
TEST(atomic, a_thread_that_waits_does_not_work) {
  CHECK(sleeps_until<char>('a', 'b'));
  CHECK(sleeps_until<int>(-5, 5));
  CHECK(sleeps_until<with_padding>({'a', 1}, {'b', 1}));
  CHECK(sleeps_until<float>(-0.5F, 0.5F));
  CHECK(sleeps_until<long long>(1LL << 40, 0));
  CHECK(sleeps_until<large>({{1}}, {{2}}));
}
/// The same value each time, but with such a byte between the members.
static with_padding first_letter(int padding) {
  with_padding result;
  std::memset(static_cast<void *>(&result), padding, sizeof(result));
  result.letter = 'a';
  result.number = 1;
  return result;
}
// A system compares all bytes of an object. In an ordinary one those between
// the members have any value, and they are no reason to look again and again.
TEST(atomic, a_thread_that_waits_at_an_ordinary_object_does_not_work) {
  with_padding object = first_letter(0xff);
  const hs::atomic_ref<with_padding> value(object);
  CHECK(work_while_waiting(value, first_letter(0x11), {'b', 1}) < 0.02);
}
#endif

// The last test of this file. A thread that is counted for ever would make each
// notify_one() at its place ask the system.
TEST(atomic, nobody_is_counted_after_waking_up) {
  int sleepers = 0;
  for (const hs::detail::atoms::bed &one : hs::detail::atoms::beds) {
    sleepers += one.sleepers;
  }
  CHECK_EQ(sleepers, 0);
}

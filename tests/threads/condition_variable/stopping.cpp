// Waits that end when somebody asks to stop.
#include "check.hpp"
#include "threads/times.hpp"

#include <headstart/barrier.hpp>
#include <headstart/condition_variable.hpp>

namespace hs = headstart;

namespace {

/// One thread waits in one of three ways, and the other one can end that.
struct meeting {
  int way = 0;
  hs::mutex door;
  hs::condition_variable_any changed;
  hs::stop_source source;
  bool ready = false;
  int looks_without_lock = 0;

  bool wait() {
    hs::unique_lock guard(door);
    const auto look = [&] {
      looks_without_lock += guard.owns_lock() ? 0 : 1;
      return ready;
    };
    const hs::stop_token token = source.get_token();
    bool said = false;
    if (way == 0) {
      said = changed.wait(guard, token, look);
    } else if (way == 1) {
      said = changed.wait_for(guard, token, check::hours{1}, look);
    } else {
      const auto late = check::clock::in(3600000);
      said = changed.wait_until(guard, token, late, look);
    }
    looks_without_lock += guard.owns_lock() ? 0 : 1;
    return said;
  }
};
template <class Act> void in_each_way(Act act) {
  for (int way = 0; way < 3; ++way) {
    meeting one;
    one.way = way;
    act(one);
    CHECK_EQ(one.looks_without_lock, 0);
  }
}

} // namespace

TEST(condition_variable_any, sleeps_until_somebody_asks_to_stop) {
  in_each_way([](meeting &one) {
    bool said = true;
    CHECK(check::sleeps_until(
        "a request to stop", [&] { said = one.wait(); },
        [&] { one.source.request_stop(); }));
    CHECK(!said);
  });
}

// The function has the last word. The thread that asks still has the lock.
TEST(condition_variable_any, looks_once_more_after_a_request) {
  in_each_way([](meeting &one) {
    bool said = false;
    CHECK(check::sleeps_until(
        "a request to stop from a thread with the lock",
        [&] { said = one.wait(); },
        [&] {
          const hs::lock_guard guard(one.door);
          one.source.request_stop();
          one.ready = true;
        }));
    CHECK(said);
  });
}

// The first notice comes without a reason, so the wait goes on.
TEST(condition_variable_any, a_notice_still_ends_a_wait_with_a_token) {
  in_each_way([](meeting &one) {
    bool said = false;
    CHECK(check::sleeps_until(
        "a notice for a wait with a token", [&] { said = one.wait(); },
        [&] {
          one.changed.notify_one();
          usleep(5000);
          const hs::lock_guard guard(one.door);
          one.ready = true;
          one.changed.notify_one();
        }));
    CHECK(said);
    CHECK(!one.source.stop_requested());
  });
}

// The function may change the token that the wait began with.
TEST(condition_variable_any, waits_for_the_token_it_got) {
  meeting one;
  hs::stop_token token = one.source.get_token();
  bool said = true;
  CHECK(check::sleeps_until(
      "a request to stop for a token that is gone",
      [&] {
        hs::unique_lock guard(one.door);
        said = one.changed.wait(guard, token, [&] {
          token = hs::stop_token();
          return false;
        });
      },
      [&] { one.source.request_stop(); }));
  CHECK(!said);
}

namespace {

/// Four threads wait at the same place, each with a token of its own.
struct four_waits {
  hs::mutex door;
  hs::condition_variable_any changed;
  hs::stop_source sources[4];
  int waiting = 0;
  int ended = 0;

  void wait(int number) {
    hs::unique_lock guard(door);
    ++waiting;
    changed.wait(guard, sources[number].get_token(), [] { return false; });
    ++ended;
  }
  void expect(const int &count, int wanted) {
    hs::unique_lock guard(door);
    while (count != wanted) {
      guard.unlock();
      usleep(100);
      guard.lock();
    }
  }
  void ask() {
    expect(waiting, 4);
    usleep(10000); // until they sleep
    for (int number = 3; number >= 0; --number) {
      sources[number].request_stop();
      expect(ended, 4 - number);
    }
  }
};

} // namespace

// The system may wake another thread first than the one that has to stop.
TEST(condition_variable_any, a_request_reaches_the_right_one_of_four) {
  four_waits all;
  check::together(
      5, "requests to stop for one after the other",
      [&](int number) { number == 4 ? all.ask() : all.wait(number); });
  CHECK_EQ(all.ended, 4);
}

TEST(condition_variable_any, gives_up_in_time_with_a_token) {
  meeting one;
  hs::unique_lock guard(one.door);
  const hs::stop_token token = one.source.get_token();
  const auto no = [] { return false; };
  const double begin = check::seconds();
  CHECK(!one.changed.wait_for(guard, token, check::milliseconds{20}, no));
  const double middle = check::seconds();
  CHECK(check::lasted(middle - begin, 0.02));
  CHECK(!one.changed.wait_until(guard, token, check::clock::in(20), no));
  CHECK(check::lasted(check::seconds() - middle, 0.0199));
  CHECK(guard.owns_lock());
}

namespace {

/// Each request comes at another moment between the look at the function and
/// the sleep. If one got lost, the thread would sleep for ever.
struct moment {
  hs::barrier<> both = hs::barrier<>(2);
  hs::mutex door;
  hs::condition_variable_any changed;
  hs::stop_source source;
  int looked = -1;
  int wrong = 0;

  void wait(int round) {
    hs::unique_lock guard(door);
    wrong += changed.wait(guard, source.get_token(), [&] {
      __atomic_store_n(&looked, round, __ATOMIC_RELAXED);
      return false;
    });
  }
  void ask(int round) {
    check::until(
        [&] { return __atomic_load_n(&looked, __ATOMIC_RELAXED) == round; });
    for (int step = 0; step < round % 500; ++step) {
      hs::detail::arch::relax();
    }
    source.request_stop();
  }
  void play(int number, int round) {
    if (number == 0) {
      source = hs::stop_source();
    }
    both.arrive_and_wait();
    number == 0 ? wait(round) : ask(round);
    both.arrive_and_wait();
  }
};

} // namespace

TEST(condition_variable_any, no_request_to_stop_gets_lost) {
  moment one;
  check::meet("a request at a bad moment",
              [&](int number, int round) { one.play(number, round); });
  CHECK_EQ(one.wrong, 0);
}

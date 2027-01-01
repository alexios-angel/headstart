// One thread asks others to stop.
//
// Run these with -fsanitize=thread, too, when something changes here. Of 21
// mistakes that were planted in the header only ThreadSanitizer noticed four:
// those in the order of what other threads see, which x86-64 keeps by itself.
#include "check.hpp"
#include "threads/times.hpp"

#include <headstart/barrier.hpp>
#include <headstart/stop_token.hpp>

namespace hs = headstart;

/// Four threads ask. Says whether one of them was the first, and the function
/// ran once.
static bool four_ask() {
  hs::stop_source source;
  int first = 0;
  int runs = 0;
  const hs::stop_callback counts(source.get_token(),
                                 [&] { check::count_if(runs, true); });
  check::together(4, "four threads that ask", [&](int) {
    hs::stop_source mine(source);
    check::count_if(first, mine.request_stop());
  });
  return first == 1 && runs == 1;
}
TEST(stop_source, is_heard_once) {
  check::again(300, [] { CHECK(four_ask()); });
}

/// One thread writes a number and asks, and three others read it when they see
/// that. Says how many of them read something else.
static int read_when_asked() {
  hs::stop_source source;
  int number = 0;
  int wrong = 0;
  check::together(4, "three threads that look at a token", [&](int thread) {
    if (thread == 0) {
      number = 7;
      source.request_stop();
      return;
    }
    const hs::stop_token token = source.get_token();
    check::until([&] { return token.stop_requested(); });
    check::count_if(wrong, number != 7);
  });
  return wrong;
}
TEST(stop_token, shows_what_was_done_before) {
  check::again(300, [] { CHECK_EQ(read_when_asked(), 0); });
}

/// How often a token says that nobody can ask any more.
static int doubts(const hs::stop_token &token) {
  int count = 0;
  for (int look = 0; look < 20; ++look) {
    count += token.stop_possible() ? 0 : 1;
  }
  return count;
}
// The only source asks and goes. No token may doubt it in between.
TEST(stop_token, never_doubts_a_source_that_asks) {
  hs::stop_source source;
  hs::stop_token token = source.get_token();
  hs::barrier<> both(2);
  int wrong = 0;
  check::meet("a source that asks and goes", [&](int number, int) {
    both.arrive_and_wait();
    if (number == 0) {
      source.request_stop();
      source = hs::stop_source(hs::nostopstate);
    } else {
      wrong += doubts(token);
    }
    both.arrive_and_wait();
    if (number == 0) {
      source = hs::stop_source();
      token = source.get_token();
    }
  });
  CHECK_EQ(wrong, 0);
}

// Such a function takes no room. What stands beside it must not lie elsewhere.
TEST(stop_callback, runs_a_function_without_members) {
  static int calls = 0;
  hs::stop_source source;
  const hs::stop_callback counts(source.get_token(), [] { ++calls; });
  source.request_stop();
  CHECK_EQ(calls, 1);
  const hs::stop_callback late(source.get_token(), [] { ++calls; });
  CHECK_EQ(calls, 2);
}

// While the function runs, another thread ends the callback, and has to wait.
TEST(stop_callback, ends_after_its_function) {
  hs::stop_source source;
  long waiting = 0;
  bool slept = false;
  bool over = false;
  bool was_over = false;
  auto *const callback = new hs::stop_callback(source.get_token(), [&] {
    slept = !check::has_system || check::falls_asleep(waiting);
    over = true;
  });
  int inside = 0;
  const hs::stop_callback says_so(source.get_token(), [&] {
    __atomic_store_n(&inside, 1, __ATOMIC_RELEASE);
  });
  check::together(2, "the end of a function that runs", [&](int number) {
    if (number == 0) {
      source.request_stop();
      return;
    }
    check::until(
        [&] { return __atomic_load_n(&inside, __ATOMIC_ACQUIRE) != 0; });
    __atomic_store_n(&waiting, check::this_thread(), __ATOMIC_RELAXED);
    delete callback;
    was_over = over;
  });
  CHECK(slept);
  CHECK(was_over);
}

/// One thread asks while a function of the other one comes and goes. Says how
/// often it ran.
static int come_and_go(const hs::stop_token &token) {
  int calls = 0;
  {
    const hs::stop_callback counts(token, [&] { ++calls; });
  }
  return calls; // Nobody may write to it any more.
}
TEST(stop_callback, is_quiet_after_its_end) {
  hs::stop_source source;
  hs::barrier<> both(2);
  int wrong = 0;
  check::meet("a function that comes and goes", [&](int number, int) {
    if (number == 0) {
      source = hs::stop_source();
    }
    both.arrive_and_wait();
    if (number == 0) {
      source.request_stop();
    } else {
      wrong += come_and_go(source.get_token()) > 1 ? 1 : 0;
    }
    both.arrive_and_wait();
  });
  CHECK_EQ(wrong, 0);
}

/// Gives a token three functions again and again, until somebody has asked.
/// Says how often one ran twice, or not at all although it was too late.
static int come_and_go_until_asked(const hs::stop_token &token) {
  int wrong = 0;
  bool asked = false;
  while (!asked) {
    asked = token.stop_requested();
    int calls[3] = {};
    {
      const hs::stop_callback a(token, [&] { ++calls[0]; });
      const hs::stop_callback b(token, [&] { ++calls[1]; });
      const hs::stop_callback c(token, [&] { ++calls[2]; });
    }
    for (const int count : calls) {
      wrong += count > 1 || (asked && count == 0) ? 1 : 0;
    }
  }
  return wrong;
}
/// Two threads do that while a third one asks.
static int come_and_go_together() {
  hs::stop_source source;
  int wrong = 0;
  check::together(3, "functions of two threads", [&](int number) {
    if (number == 0) {
      usleep(20);
      source.request_stop();
      return;
    }
    check::count_if(wrong, come_and_go_until_asked(source.get_token()) != 0);
  });
  return wrong;
}
TEST(stop_callback, comes_and_goes_beside_others) {
  check::again(300, [] { CHECK_EQ(come_and_go_together(), 0); });
}

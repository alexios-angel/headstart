// Several threads want to do what has to be done once.
#include "check.hpp"
#include "threads/together.hpp"

#include <headstart/mutex.hpp>

namespace hs = headstart;

TEST(call_once, everybody_waits_for_the_first) {
  int calls = 0;
  int too_early = 0;
  hs::once_flag slow;
  check::together(4, "call_once", [&](int) {
    hs::call_once(slow, [&] {
      usleep(30000);
      ++calls;
    });
    // `calls` isn't atomic, so call_once() has to make this right.
    check::count_if(too_early, calls != 1);
  });
  CHECK_EQ(calls, 1);
  CHECK_EQ(too_early, 0);
}

TEST(call_once, many_flags_one_after_the_other) {
  static hs::once_flag flags[5000];
  static int values[5000];
  int wrong = 0;
  check::together(4, "many calls of call_once", [&](int) {
    for (int i = 0; i < 5000; ++i) {
      hs::call_once(flags[i], [&](int value) { values[i] += value; }, i + 1);
      check::count_if(wrong, values[i] != i + 1);
    }
  });
  CHECK_EQ(wrong, 0);
}

struct visitor {
  int visits = 0;
  void enter(int more) { visits += more; }
};
TEST(call_once, calls_a_member) {
  hs::once_flag flag;
  visitor one;
  hs::call_once(flag, &visitor::enter, one, 5);
  hs::call_once(flag, &visitor::enter, &one, 5);
  CHECK_EQ(one.visits, 5);
}

#if HEADSTART_EXCEPTIONS
struct fails_three_times {
  int tries = 0;
  void operator()() {
    usleep(5000);
    if (++tries <= 3) {
      throw tries;
    }
  }
};
/// Whether that ends without an exception.
static bool works(hs::once_flag &flag, fails_three_times &act) {
  try {
    hs::call_once(flag, act);
    return true;
  } catch (int) {
    return false;
  }
}
// Each time another thread that has waited tries it again.
TEST(call_once, the_next_one_tries_what_failed) {
  hs::once_flag flag;
  fails_three_times act;
  int done = 0;
  check::together(6, "call_once after an exception",
                  [&](int) { check::count_if(done, works(flag, act)); });
  CHECK_EQ(act.tries, 4);
  CHECK_EQ(done, 3);
}
#endif

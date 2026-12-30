// Threads that work until somebody asks them to stop.
#include "check.hpp"
#include "threads/times.hpp"

#include <headstart/condition_variable.hpp>
#include <headstart/thread.hpp>

namespace hs = headstart;

/// Works until somebody asks, and counts that.
static void work(const hs::stop_token &token, int *stopped) {
  check::until([&] { return token.stop_requested(); });
  __atomic_fetch_add(stopped, 1, __ATOMIC_RELAXED);
}

TEST(jthread, ends_its_function_at_the_end_of_its_life) {
  int stopped = 0;
  check::together(1, "the end of a jthread", [&](int) {
    const hs::jthread worker(work, &stopped);
    CHECK_EQ(__atomic_load_n(&stopped, __ATOMIC_RELAXED), 0);
  });
  CHECK_EQ(stopped, 1);
}

TEST(jthread, ends_the_old_function_before_it_takes_another) {
  int first = 0;
  int second = 0;
  check::together(1, "a jthread that takes another one", [&](int) {
    hs::jthread worker(work, &first);
    worker = hs::jthread(work, &second);
    CHECK_EQ(first, 1);
    CHECK_EQ(__atomic_load_n(&second, __ATOMIC_RELAXED), 0);
    CHECK(worker.joinable() && !worker.get_stop_token().stop_requested());
  });
  CHECK_EQ(second, 1);
}

/// Works until somebody asks, and looks then which thread an object stands for.
static void look_at_the_end(const hs::stop_token &token,
                            const hs::jthread *object, hs::jthread::id *seen) {
  int stopped = 0;
  work(token, &stopped);
  *seen = object->get_id();
}
// Until it has ended, the old thread may look at the object.
TEST(jthread, stands_for_the_old_thread_until_that_has_ended) {
  hs::jthread::id seen;
  hs::jthread::id old;
  check::together(1, "a jthread that looks at itself", [&](int) {
    hs::jthread worker;
    worker = hs::jthread(look_at_the_end, &worker, &seen);
    old = worker.get_id();
    worker = hs::jthread();
    CHECK(!worker.joinable());
  });
  CHECK(seen == old && old != hs::jthread::id());
}

namespace {

/// Waits for something that never comes, and counts how often it looks.
struct patient {
  hs::mutex door;
  hs::condition_variable_any changed;
  int looks = 0;

  void wait(const hs::stop_token &token) {
    hs::unique_lock guard(door);
    changed.wait(guard, token, [&] {
      __atomic_fetch_add(&looks, 1, __ATOMIC_RELAXED);
      return false;
    });
  }
};

} // namespace

// What a jthread is for: its function sleeps, and still ends at once.
TEST(jthread, wakes_a_function_that_waits) {
  patient one;
  check::together(1, "a jthread whose function waits", [&](int) {
    const hs::jthread worker(
        [&one](const hs::stop_token &token) { one.wait(token); });
    check::until(
        [&] { return __atomic_load_n(&one.looks, __ATOMIC_RELAXED) != 0; });
  });
  CHECK(one.looks >= 2);
}

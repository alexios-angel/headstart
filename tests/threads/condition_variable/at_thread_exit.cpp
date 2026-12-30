// Notices that a thread sends when it has ended.
#include "check.hpp"
#include "threads/together.hpp"

#include <headstart/condition_variable.hpp>

namespace hs = headstart;

namespace {

/// Takes a while to end, and says so.
struct slow {
  int *ended = nullptr;
  ~slow() {
    usleep(20000);
    ++*ended;
  }
};
struct meeting {
  hs::mutex door;
  hs::condition_variable changed;
  hs::condition_variable also_changed;
  int ready = 0;
  int ended = 0;

  void end_slowly() {
    static thread_local slow last;
    last.ended = &ended;
    hs::unique_lock guard(door);
    ++ready;
    hs::notify_all_at_thread_exit(
        changed, static_cast<hs::unique_lock<hs::mutex> &&>(guard));
    CHECK(!guard.owns_lock() && guard.mutex() == nullptr);
  }
};

} // namespace

TEST(notify_all_at_thread_exit, comes_after_the_last_variable_of_the_thread) {
  meeting one;
  int seen = 0;
  check::together(4, "a notice from a thread that has ended", [&](int number) {
    if (number == 0) {
      one.end_slowly();
      return;
    }
    hs::unique_lock guard(one.door);
    one.changed.wait(guard, [&] { return one.ready == 1; });
    seen += one.ended;
  });
  CHECK_EQ(seen, 3);
}

// Whoever has the lock again knows that the thread is over.
static void delete_what_a_thread_has_used() {
  auto *const one = new meeting;
  check::together(
      2, "a condition variable that goes with its thread", [&](int number) {
        hs::unique_lock guard(one->door);
        if (number == 0) {
          ++one->ready;
          hs::notify_all_at_thread_exit(
              one->changed, static_cast<hs::unique_lock<hs::mutex> &&>(guard));
          return;
        }
        one->changed.wait(guard, [&] { return one->ready == 1; });
        guard.unlock();
        delete one;
      });
}
TEST(notify_all_at_thread_exit, is_the_last_thing_that_a_thread_does) {
  check::again(200, delete_what_a_thread_has_used);
}

TEST(notify_all_at_thread_exit, can_be_asked_for_more_than_once) {
  meeting one;
  meeting other;
  check::together(3, "two notices from one thread", [&](int number) {
    if (number == 0) {
      one.end_slowly();
      other.end_slowly();
      return;
    }
    meeting &mine = number == 1 ? one : other;
    hs::unique_lock guard(mine.door);
    mine.changed.wait(guard, [&] { return mine.ready == 1; });
  });
  CHECK_EQ(one.ready + other.ready, 2);
  CHECK_EQ(one.ended + other.ended, 1);
}

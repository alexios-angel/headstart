// A latch opens once and stays open.
#include "check.hpp"
#include "threads/times.hpp"

#include <headstart/latch.hpp>

namespace hs = headstart;

static_assert(hs::latch::max() >= 0x7fffffff);
static_assert(!__is_constructible(hs::latch, const hs::latch &));

CONSTEXPR_TEST(latch, opens_after_the_last_step) {
  hs::latch door(6);
  CHECK(!door.try_wait());
  door.count_down();
  door.count_down(2);
  door.count_down(0);
  CHECK(!door.try_wait());
  door.arrive_and_wait(3);
  CHECK(door.try_wait());
  door.wait();
  const hs::latch open(0);
  open.wait();
  CHECK(open.try_wait());
}

/// Three threads write a number each, and then two others read them. Says how
/// many of these see something else.
static int read_behind_a_latch() {
  hs::latch ready(3);
  int numbers[3] = {};
  int wrong = 0;
  check::together(5, "a latch with three steps", [&](int number) {
    if (number < 3) {
      numbers[number] = number + 1;
      ready.count_down();
      return;
    }
    ready.wait();
    check::count_if(wrong, numbers[0] + numbers[1] + numbers[2] != 6);
  });
  return wrong;
}
TEST(latch, threads_see_what_was_done_before) {
  int wrong = 0;
  for (int round = check::times(500); round != 0; --round) {
    wrong += read_behind_a_latch();
  }
  CHECK_EQ(wrong, 0);
}

TEST(latch, wakes_everybody_who_sleeps) {
  hs::latch door(2);
  int through = 0;
  check::together(5, "a latch that opens late", [&](int number) {
    if (number == 0) {
      usleep(20000);
      door.count_down();
      usleep(20000);
      door.count_down();
      return;
    }
    door.wait();
    check::count_if(through, true);
  });
  CHECK_EQ(through, 4);
}

TEST(latch, a_thread_that_waits_does_not_work) {
  hs::latch door(1);
  CHECK(check::sleeps_until(
      "a latch that opens after a while", [&] { door.wait(); },
      [&] { door.count_down(); }));
}

/// The thread that waits ends the life of the latch.
static void delete_a_latch() {
  auto *const done = new hs::latch(2);
  check::together(2, "a latch that ends", [&](int number) {
    if (number == 0) {
      done->count_down();
    } else {
      done->arrive_and_wait();
      delete done;
    }
  });
}
TEST(latch, may_end_after_the_last_step) {
  for (int round = check::times(200); round != 0; --round) {
    delete_a_latch();
  }
}

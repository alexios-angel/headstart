// Notices of the thread that ends the program.
// needs: googlemock
#include "check.hpp"

#include <headstart/condition_variable.hpp>

#include <cstdlib>
#include <unistd.h>

namespace hs = headstart;

static hs::mutex door;
static hs::condition_variable changed;
static bool looks = false;

/// Runs after all that is given to atexit() later.
static void look_at_the_door() {
  if (looks) {
    _exit(door.try_lock() ? 7 : 8);
  }
}
static const int known = std::atexit(look_at_the_door);

TEST(notify_all_at_thread_exit, unlocks_at_the_end_of_the_program) {
  CHECK_EQ(known, 0);
  EXPECT_EXIT(
      {
        looks = true;
        hs::notify_all_at_thread_exit(changed, hs::unique_lock(door));
        std::exit(0);
      },
      testing::ExitedWithCode(7), "");
}

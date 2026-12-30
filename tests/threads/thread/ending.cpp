// A thread that nobody joins ends the program.
// needs: googlemock
#include "check.hpp"
#include "threads/together.hpp"

#include <headstart/thread.hpp>

namespace hs = headstart;

TEST(thread, ends_the_program_if_nobody_joins_it) {
  EXPECT_DEATH({ const hs::thread worker([] {}); }, "");
  EXPECT_DEATH(
      {
        hs::thread worker([] {});
        worker = hs::thread();
      },
      "");
}
TEST(thread, ends_the_program_if_a_jthread_ends_itself) {
  EXPECT_DEATH(
      {
        int stored = 0;
        hs::jthread worker;
        worker = hs::jthread([&] {
          check::until(
              [&] { return __atomic_load_n(&stored, __ATOMIC_ACQUIRE) == 1; });
          worker = hs::jthread();
        });
        __atomic_store_n(&stored, 1, __ATOMIC_RELEASE);
      },
      "");
}
#if HEADSTART_EXCEPTIONS
TEST(thread, ends_the_program_if_an_exception_leaves_it) {
  EXPECT_DEATH(hs::thread([] { throw 1; }).join(), "");
}
#endif

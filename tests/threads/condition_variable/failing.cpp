// Locks that throw when a condition variable unlocks them.
#include "check.hpp"
#include "threads/together.hpp"

#include <headstart/condition_variable.hpp>

namespace hs = headstart;

#if HEADSTART_EXCEPTIONS
namespace {
struct stuck {
  static void lock() {}
  static void unlock() { throw 1; }
};
} // namespace

// Nobody is counted as waiting afterwards, or the end of `never` would wait.
TEST(condition_variable_any, forgets_a_thread_that_cannot_unlock) {
  bool threw = false;
  check::together(1, "the end of a condition variable", [&](int) {
    hs::condition_variable_any never;
    stuck door;
    try {
      never.wait(door);
    } catch (int) {
      threw = true;
    }
  });
  CHECK(threw);
}
#endif

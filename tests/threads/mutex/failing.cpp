// Locks that throw when somebody wants them.
#include "check.hpp"

#include <headstart/mutex.hpp>

namespace hs = headstart;

#if HEADSTART_EXCEPTIONS
namespace {
/// Fails when it is locked for the time that `bad` says.
struct fragile {
  int bad = 0;
  int locked = 0;

  void lock() {
    if (--bad == 0) {
      throw 1;
    }
    ++locked;
  }
  bool try_lock() {
    lock();
    return true;
  }
  void unlock() { --locked; }
};
} // namespace

/// Whether everything is unlocked again after an act that throws.
template <class Act> static bool leaves_nothing_locked(Act act) {
  for (int which = 0; which < 3; ++which) {
    fragile all[3];
    all[which].bad = 1;
    bool threw = false;
    try {
      act(all[0], all[1], all[2]);
    } catch (int) {
      threw = true;
    }
    if (!threw || all[0].locked != 0 || all[1].locked != 0 ||
        all[2].locked != 0) {
      return false;
    }
  }
  return true;
}
TEST(lock, unlocks_the_others_if_one_throws) {
  CHECK(leaves_nothing_locked([](auto &...all) { hs::lock(all...); }));
  CHECK(leaves_nothing_locked(
      [](auto &...all) { static_cast<void>(hs::try_lock(all...)); }));
  CHECK(leaves_nothing_locked(
      [](auto &...all) { const hs::scoped_lock guard(all...); }));
}

TEST(unique_lock, owns_nothing_if_the_mutex_throws) {
  fragile door;
  door.bad = 1;
  hs::unique_lock guard(door, hs::defer_lock);
  bool threw = false;
  try {
    guard.lock();
  } catch (int) {
    threw = true;
  }
  CHECK(threw && !guard);
  CHECK_EQ(door.locked, 0);
}
#endif

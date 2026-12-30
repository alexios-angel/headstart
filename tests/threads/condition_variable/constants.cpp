// Condition variables in a constant, where nobody can send a notice.
#include "check.hpp"
#include "threads/times.hpp"

#include <headstart/condition_variable.hpp>

namespace hs = headstart;

template <class Condition> static HEADSTART_CONSTEXPR20 bool looks_first() {
  hs::mutex door;
  hs::unique_lock guard(door);
  Condition changed;
  changed.notify_one();
  changed.notify_all();
  changed.wait(guard, [] { return true; });
  constexpr check::milliseconds one{1};
  constexpr check::clock::time_point past{1};
  // Without a system no thread sleeps, so it is always awake too early.
  const auto end = changed.wait_for(guard, one);
  return changed.wait_for(guard, one, [] { return true; }) &&
         !changed.wait_for(guard, one, [] { return false; }) &&
         !changed.wait_until(guard, past, [] { return false; }) &&
         (end == hs::cv_status::timeout || !check::has_system) &&
         changed.wait_until(guard, past) == hs::cv_status::timeout && guard;
}
CONSTEXPR_20_TEST(condition_variable, does_not_wait_for_what_is_there) {
  CHECK(looks_first<hs::condition_variable>());
  CHECK(looks_first<hs::condition_variable_any>());
}

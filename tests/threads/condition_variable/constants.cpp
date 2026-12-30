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

// In a constant only the function itself can ask to stop.
CONSTEXPR_20_TEST(condition_variable_any, a_request_to_stop_ends_a_wait) {
  hs::mutex door;
  hs::unique_lock guard(door);
  hs::condition_variable_any changed;
  hs::stop_source source;
  const auto yes = [] { return true; };
  const auto no = [] { return false; };
  constexpr check::milliseconds one{1};
  constexpr check::clock::time_point past{1};
  CHECK(changed.wait(guard, source.get_token(), yes));
  CHECK(changed.wait(guard, {}, yes));
  CHECK(!changed.wait_for(guard, source.get_token(), one, no));
  CHECK(!changed.wait_until(guard, source.get_token(), past, no));
  int looks = 0;
  CHECK(!changed.wait(guard, source.get_token(), [&] {
    ++looks;
    source.request_stop();
    return false;
  }));
  CHECK_EQ(looks, 2);
  CHECK(!changed.wait(guard, source.get_token(), no));
  CHECK(changed.wait_for(guard, source.get_token(), one, yes));
  CHECK(guard.owns_lock());
}

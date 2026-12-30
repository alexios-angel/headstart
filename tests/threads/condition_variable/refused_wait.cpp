// In a constant nobody can send the notice.
// refused: nobody_can_notify_a_condition_variable_in_this_constant
// needs: c++20
#include <headstart/condition_variable.hpp>

namespace hs = headstart;

constexpr bool waits_for_ever() {
  hs::mutex door;
  hs::unique_lock guard(door);
  hs::condition_variable changed;
  changed.wait(guard);
  return true;
}
static_assert(waits_for_ever());

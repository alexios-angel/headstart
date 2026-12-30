// In a constant nobody can ask to stop, unless the function does so.
// refused: nobody_can_notify_a_condition_variable_in_this_constant
// needs: c++20
#include <headstart/condition_variable.hpp>

namespace hs = headstart;

constexpr bool waits_for_ever() {
  hs::mutex door;
  hs::unique_lock guard(door);
  hs::condition_variable_any changed;
  const hs::stop_source source;
  return changed.wait(guard, source.get_token(), [] { return false; });
}
static_assert(waits_for_ever());

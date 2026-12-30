// A condition_variable is only for a unique_lock<mutex>. For others there is
// condition_variable_any.
// refused: wait
#include <headstart/condition_variable.hpp>

namespace hs = headstart;

void wait(hs::condition_variable &changed, hs::timed_mutex &door) {
  hs::unique_lock guard(door);
  changed.wait(guard);
}

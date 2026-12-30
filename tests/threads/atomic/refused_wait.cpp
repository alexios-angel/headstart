// refused: nobody_can_change_the_value_that_this_constant_waits_for
#include <headstart/atomic.hpp>

constexpr int wait() {
  const headstart::atomic<int> value{3};
  value.wait(3);
  return value;
}
static_assert(wait() == 3);

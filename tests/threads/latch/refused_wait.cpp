// In a constant nobody else can make the missing step.
// refused: nobody_can_count_down_the_latch_that_this_constant_waits_for
#include <headstart/latch.hpp>

constexpr bool waits_for_ever() {
  headstart::latch door(2);
  door.arrive_and_wait();
  return true;
}
static_assert(waits_for_ever());

// In a constant nobody else arrives.
// refused: nobody_else_can_arrive_at_the_barrier_of_this_constant
#include <headstart/barrier.hpp>

constexpr bool waits_for_ever() {
  headstart::barrier<> two(2);
  two.arrive_and_wait();
  return true;
}
static_assert(waits_for_ever());

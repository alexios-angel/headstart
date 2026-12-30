// In a constant nobody can release it.
// refused: nobody_can_release_the_semaphore_that_this_constant_waits_for
#include <headstart/semaphore.hpp>

constexpr bool waits_for_ever() {
  headstart::binary_semaphore none(0);
  none.acquire();
  return true;
}
static_assert(waits_for_ever());

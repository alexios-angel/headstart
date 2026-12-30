// In a constant nobody else can unlock it.
// refused: this_constant_waits_for_a_lock_that_it_has_itself
#include <headstart/shared_mutex.hpp>

constexpr bool reads_while_it_writes() {
  headstart::shared_mutex door;
  door.lock();
  door.lock_shared();
  return true;
}
static_assert(reads_while_it_writes());

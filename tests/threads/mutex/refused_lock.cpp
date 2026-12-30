// In a constant nobody else can unlock a mutex.
// refused: this_constant_locks_what_it_has_locked_already
#include <headstart/mutex.hpp>

constexpr bool locks_twice() {
  headstart::mutex one;
  one.lock();
  one.lock();
  return true;
}
static_assert(locks_twice());

// Somebody has to join a thread or detach it, in a constant as well.
// refused: terminate
// needs: c++20
#include <headstart/thread.hpp>

constexpr bool forgets_a_thread() {
  const headstart::thread worker([] {});
  return true;
}
static_assert(forgets_a_thread());

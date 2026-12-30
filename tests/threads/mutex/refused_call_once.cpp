// A function that calls itself with the same flag would wait for its own end.
// refused: this_constant_calls_a_function_again_that_should_run_once
// needs: c++20
#include <headstart/mutex.hpp>

namespace hs = headstart;

constexpr bool calls_itself() {
  hs::once_flag flag;
  hs::call_once(flag, [&] { hs::call_once(flag, [] {}); });
  return true;
}
static_assert(calls_itself());

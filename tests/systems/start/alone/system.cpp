// The system without a C library in between.
#include "alone.hpp"

int main(int, char **arguments, char **variables) {
  namespace sys = alone::sys;
  CHECK(variables == environ && variables == arguments + 2);
  const long long begin = sys::time_now(true);
  alone::sleep_for(2000000);
  CHECK(sys::time_now(true) - begin >= 2000000);
  unsigned char chance[16] = {};
  CHECK(sys::random_bytes(chance, sizeof(chance)).value == 16);
  CHECK(sys::open_file("/no/such/file", sys::to_read, sys::as_it_was).failed());
  CHECK(sys::count_processors() >= 1);
  sys::end_program(alone::wrong);
}

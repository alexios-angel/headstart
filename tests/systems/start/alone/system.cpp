// The system without a C library in between.
#include "alone.hpp"

int main() {
  namespace sys = alone::sys;
  auto *const memory = static_cast<char *>(sys::get_pages(100000));
  CHECK(memory != nullptr && memory[99999] == 0);
  memory[99999] = 1;
  sys::give_pages_back(memory, 100000);

  const long long begin = sys::time_now(true);
  CHECK(sys::time_now(false) > 1750000000LL * 1000000000);
  sys::sleep_for(2000000);
  CHECK(sys::time_now(true) - begin >= 2000000);

  unsigned char chance[16] = {};
  CHECK(sys::random_bytes(chance, sizeof(chance)).value == 16);
  const int value = 3;
  CHECK(!sys::wait_while(&value, 3, 1000000));
  CHECK(sys::open_file("/no/such/file", sys::to_read, sys::as_it_was).failed());
  sys::end_program(alone::wrong);
}

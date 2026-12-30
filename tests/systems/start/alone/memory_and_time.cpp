// Memory, clocks and a wait with an end, which every system has.
#include "alone.hpp"

int main() {
  namespace sys = alone::sys;
  auto *const memory = static_cast<char *>(sys::get_pages(100000));
  CHECK(memory != nullptr && memory[0] == 0 && memory[99999] == 0);
  memory[99999] = 1;
  sys::give_pages_back(memory, 100000);
  CHECK(sys::get_pages(~alone::size_t{0} - 5000) == nullptr);

  CHECK(sys::time_now(false) > 1750000000LL * 1000000000);
  const int value = 3;
  CHECK(sys::wait_while(&value, 4, -1)); // There is another value already.
  const long long begin = sys::time_now(true);
  while (sys::wait_while(&value, 3, 2000000)) {
    // It ended without a reason.
  }
  CHECK(sys::time_now(true) - begin >= 2000000);
  sys::wake(&value, true);
  sys::give_way();
  return alone::wrong;
}

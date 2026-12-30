// The library that changes the value and wakes them.
#include "support/shared_libraries/waiting.hpp"

namespace hs = headstart;

void waker::change(hs::atomic<int> &value) {
  value.store(1);
  value.notify_one();
}
void waker::change(hs::atomic<long long> &value) {
  value.store(1);
  value.notify_one();
}
void waker::lock(hs::recursive_mutex &door) { door.lock(); }
bool waker::is_timeout(hs::error_code code) {
  return code == hs::make_error_code(hs::errc::timed_out);
}
void waker::add(hs::atomic<large> &sum, int times) { add_ones(sum, times); }

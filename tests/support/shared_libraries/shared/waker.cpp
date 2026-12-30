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
void waker::add(hs::atomic<large> &sum, int times) { add_ones(sum, times); }

// The library whose threads sleep until a value changes.
#include "support/shared_libraries/waiting.hpp"

namespace hs = headstart;

void sleeper::wait(const hs::atomic<int> &value) { value.wait(0); }
void sleeper::wait(const hs::atomic<long long> &value) { value.wait(0); }
void sleeper::add(hs::atomic<large> &sum, int times) { add_ones(sum, times); }

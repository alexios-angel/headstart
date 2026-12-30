#ifndef HEADSTART_TESTS_SUPPORT_WAITING_HPP
#define HEADSTART_TESTS_SUPPORT_WAITING_HPP

/// \file
/// Two shared libraries that hide their names and use the same atomic objects,
/// locks and errors.

#include <headstart/atomic.hpp>
#include <headstart/mutex.hpp>
#include <headstart/system_error.hpp>

/// No processor can change it at once, so all threads need the same lock.
struct large {
  int numbers[9];
};
/// Each library has one of its own.
inline void add_ones(headstart::atomic<large> &sum, int times) {
  for (int i = 0; i < times; ++i) {
    large now = sum.load();
    large next = now;
    do {
      next = now;
      ++next.numbers[8];
    } while (!sum.compare_exchange_weak(now, next));
  }
}

namespace sleeper {
HEADSTART_ONE_PER_PROGRAM void wait(const headstart::atomic<int> &value);
HEADSTART_ONE_PER_PROGRAM void wait(const headstart::atomic<long long> &value);
HEADSTART_ONE_PER_PROGRAM void add(headstart::atomic<large> &sum, int times);
HEADSTART_ONE_PER_PROGRAM void lock(headstart::recursive_mutex &door);
HEADSTART_ONE_PER_PROGRAM headstart::error_code timeout();
} // namespace sleeper

namespace waker {
HEADSTART_ONE_PER_PROGRAM void change(headstart::atomic<int> &value);
HEADSTART_ONE_PER_PROGRAM void change(headstart::atomic<long long> &value);
HEADSTART_ONE_PER_PROGRAM void add(headstart::atomic<large> &sum, int times);
HEADSTART_ONE_PER_PROGRAM void lock(headstart::recursive_mutex &door);
HEADSTART_ONE_PER_PROGRAM bool is_timeout(headstart::error_code code);
} // namespace waker

#endif

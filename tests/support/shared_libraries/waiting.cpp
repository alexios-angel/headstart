// A thread in one shared library wakes a thread in another one.
#include "support/shared_libraries/waiting.hpp"
#include "check.hpp"
#include "threads/together.hpp"

namespace hs = headstart;

template <class T> static void wake_the_other(const char *what) {
  hs::atomic<T> value{0};
  check::together(2, what, [&](int number) {
    if (number == 0) {
      sleeper::wait(value);
    } else {
      usleep(20000); // until the other one sleeps
      waker::change(value);
    }
  });
}
TEST(shared_libraries, wake_each_others_threads) {
  wake_the_other<int>("an int that another library changes");
  wake_the_other<long long>("a long long that another library changes");
}

TEST(shared_libraries, lock_the_same_object) {
  hs::atomic<large> sum{large{}};
  const int times = 20000;
  check::together(2, "a sum in two libraries", [&](int number) {
    check::stay_on(number);
    number == 0 ? sleeper::add(sum, times) : waker::add(sum, times);
  });
  CHECK_EQ(sum.load().numbers[8], 2 * times);
}

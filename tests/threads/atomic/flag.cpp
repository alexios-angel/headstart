// atomic_flag and the functions for it.
#include "check.hpp"

#include <headstart/atomic.hpp>

namespace hs = headstart;

CONSTEXPR_TEST(atomic_flag, members) {
  hs::atomic_flag flag;
  CHECK(!flag.test());
  CHECK(!flag.test_and_set());
  CHECK(flag.test_and_set(hs::memory_order_acquire));
  CHECK(flag.test(hs::memory_order_relaxed));
  flag.wait(false);
  flag.clear(hs::memory_order_release);
  flag.wait(true);
  flag.notify_one();
  flag.notify_all();
  CHECK(!flag.test());
}

namespace {
template <class Flag> constexpr void check_functions(Flag *flag) {
  CHECK(!hs::atomic_flag_test(flag));
  CHECK(!hs::atomic_flag_test_and_set(flag));
  CHECK(hs::atomic_flag_test_and_set_explicit(flag, hs::memory_order_relaxed));
  hs::atomic_flag_wait(flag, false);
  hs::atomic_flag_clear(flag);
  CHECK(!hs::atomic_flag_test_explicit(flag, hs::memory_order_acquire));
  hs::atomic_flag_wait_explicit(flag, true, hs::memory_order_acquire);
  hs::atomic_flag_test_and_set(flag);
  hs::atomic_flag_clear_explicit(flag, hs::memory_order_release);
  hs::atomic_flag_notify_one(flag);
  hs::atomic_flag_notify_all(flag);
  CHECK(!flag->test());
}
} // namespace

CONSTEXPR_TEST(atomic_flag, functions) {
  hs::atomic_flag flag;
  check_functions(&flag);
}

// No constant can use a volatile object.
TEST(atomic_flag, volatile_flag) {
  volatile hs::atomic_flag flag;
  check_functions(&flag);
}

// ATOMIC_FLAG_INIT of C and of std.
TEST(atomic_flag, begins_like_in_c) {
  hs::atomic_flag flag = {0};
  CHECK(!flag.test_and_set());
}

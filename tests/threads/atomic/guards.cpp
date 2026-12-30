// Locks made of each operation. They guard an ordinary number, so
// ThreadSanitizer sees when an order is too weak.
#include "check.hpp"
#include "threads/together.hpp"

#include <headstart/atomic.hpp>

namespace hs = headstart;

using hs::memory_order_acquire;
using hs::memory_order_relaxed;
using hs::memory_order_release;

/// Three threads count together. `try_lock` says whether it worked.
template <class Try, class Unlock>
static void count_together(const char *what, Try try_lock, Unlock unlock) {
  int count = 0;
  check::together(3, what, [&](int) {
    for (int i = 0; i < 30; ++i) {
      check::until(try_lock);
      ++count;
      unlock();
    }
  });
  CHECK_EQ(count, 90);
}
template <class Try, class Unlock>
static void guard(const char *what, Try try_lock, Unlock unlock) {
  check::again(100, [&] { count_together(what, try_lock, unlock); });
}

TEST(atomic, a_lock_made_of_a_flag) {
  hs::atomic_flag flag;
  guard(
      "atomic_flag", [&] { return !flag.test_and_set(memory_order_acquire); },
      [&] { flag.clear(memory_order_release); });
}

TEST(atomic, a_lock_made_of_exchange) {
  hs::atomic<char> value{'u'};
  guard(
      "exchange",
      [&] { return value.exchange('l', memory_order_acquire) == 'u'; },
      [&] { value.exchange('u', memory_order_release); });
}

TEST(atomic, a_lock_made_of_compare_exchange) {
  hs::atomic<short> value{0};
  const auto weak = [&] {
    short expected = 0;
    return value.compare_exchange_weak(expected, 1, memory_order_acquire);
  };
  const auto strong = [&] {
    short expected = 0;
    return value.compare_exchange_strong(expected, 1, memory_order_acquire,
                                         memory_order_relaxed);
  };
  guard("compare_exchange_weak", weak,
        [&] { value.store(0, memory_order_release); });
  guard("compare_exchange_strong", strong, [&] {
    short expected = 1;
    value.compare_exchange_strong(expected, 0, memory_order_release);
  });
}

TEST(atomic, a_lock_made_of_bits) {
  hs::atomic<unsigned> bits{4};
  guard(
      "fetch_or, fetch_and",
      [&] { return (bits.fetch_or(1, memory_order_acquire) & 1U) == 0; },
      [&] { bits.fetch_and(~1U, memory_order_release); });
  guard(
      "fetch_xor",
      [&] {
        unsigned free = 4;
        return bits.compare_exchange_strong(free, 5);
      },
      [&] { bits.fetch_xor(1, memory_order_release); });
}

// Everybody takes a number and waits until it is called.
TEST(atomic, a_lock_made_of_sums) {
  hs::atomic<long> next{0};
  hs::atomic<long> now{0};
  static thread_local long mine = -1;
  guard(
      "fetch_add",
      [&] {
        mine = mine < 0 ? next.fetch_add(1, memory_order_relaxed) : mine;
        return now.load(memory_order_acquire) == mine;
      },
      [&] {
        mine = -1;
        now.fetch_add(1, memory_order_release);
      });
}

TEST(atomic, a_lock_made_of_an_atomic_ref) {
  long value = 0;
  guard(
      "atomic_ref",
      [&] {
        return hs::atomic_ref<long>(value).exchange(1, memory_order_acquire) ==
               0;
      },
      [&] { hs::atomic_ref<long>(value).store(0, memory_order_release); });
}

// An exchange that fails is a load with an order of its own. Here it fails as
// soon as it is this thread's turn.
static void take_turns_with_failed_exchanges() {
  hs::atomic<int> turn{0};
  const auto comes = [&](int me) {
    int other = 1 - me;
    return !turn.compare_exchange_strong(other, other, memory_order_relaxed,
                                         memory_order_acquire);
  };
  int count = 0;
  check::together(2, "an exchange that fails", [&](int me) {
    for (int i = 0; i < 30; ++i) {
      check::until([&] { return comes(me); });
      ++count;
      turn.store(1 - me, memory_order_release);
    }
  });
  CHECK_EQ(count, 60);
}
TEST(atomic, turns_made_of_failed_exchanges) {
  check::again(100, take_turns_with_failed_exchanges);
}

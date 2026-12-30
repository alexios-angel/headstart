// The functions do the same as the members.
#include "check.hpp"

#include <headstart/atomic.hpp>

namespace hs = headstart;

namespace {

template <class Atomic> constexpr void check_functions(Atomic *a) {
  constexpr hs::memory_order relaxed = hs::memory_order_relaxed;
  hs::atomic_init(a, 1);
  CHECK(hs::atomic_is_lock_free(a));
  hs::atomic_store(a, 2);
  CHECK_EQ(hs::atomic_load(a), 2);
  hs::atomic_store_explicit(a, 3, relaxed);
  CHECK_EQ(hs::atomic_load_explicit(a, relaxed), 3);
  CHECK_EQ(hs::atomic_exchange(a, 4), 3);
  CHECK_EQ(hs::atomic_exchange_explicit(a, 5, relaxed), 4);
  hs::atomic_wait(a, 4);
  hs::atomic_wait_explicit(a, 4, relaxed);
  hs::atomic_notify_one(a);
  hs::atomic_notify_all(a);

  int expected = 4;
  CHECK(!hs::atomic_compare_exchange_strong(a, &expected, 6));
  CHECK(hs::atomic_compare_exchange_strong(a, &expected, 6));
  CHECK(!hs::atomic_compare_exchange_strong_explicit(a, &expected, 7, relaxed,
                                                     relaxed));
  while (!hs::atomic_compare_exchange_weak(a, &expected, 8)) {
  }
  while (!hs::atomic_compare_exchange_weak_explicit(a, &expected, 9, relaxed,
                                                    relaxed)) {
  }
  CHECK_EQ(a->load(), 9);
}
template <class Atomic> constexpr void check_numbers(Atomic *a) {
  constexpr hs::memory_order relaxed = hs::memory_order_relaxed;
  hs::atomic_store(a, 9);
  CHECK_EQ(hs::atomic_fetch_add(a, 1), 9);
  CHECK_EQ(hs::atomic_fetch_add_explicit(a, 2, relaxed), 10);
  CHECK_EQ(hs::atomic_fetch_sub(a, 1), 12);
  CHECK_EQ(hs::atomic_fetch_sub_explicit(a, 4, relaxed), 11);
  CHECK_EQ(hs::atomic_fetch_or(a, 8), 7);
  CHECK_EQ(hs::atomic_fetch_or_explicit(a, 16, relaxed), 15);
  CHECK_EQ(hs::atomic_fetch_and(a, 30), 31);
  CHECK_EQ(hs::atomic_fetch_and_explicit(a, 7, relaxed), 30);
  CHECK_EQ(hs::atomic_fetch_xor(a, 1), 6);
  CHECK_EQ(hs::atomic_fetch_xor_explicit(a, 7, relaxed), 7);
  CHECK_EQ(a->load(), 0);
}

} // namespace

CONSTEXPR_TEST(atomic, functions) {
  hs::atomic<int> number;
  check_functions(&number);
  check_numbers(&number);
}

// No constant can use a volatile object.
TEST(atomic, functions_for_volatile_objects) {
  volatile hs::atomic<int> number{0};
  check_functions(&number);
  check_numbers(&number);
}

CONSTEXPR_TEST(atomic, functions_with_a_type) {
  hs::atomic<long> number{1};
  hs::atomic_store<long>(&number, 2);
  CHECK_EQ(hs::atomic_load<long>(&number), 2);
  CHECK_EQ(hs::atomic_fetch_add<long>(&number, 2), 2);
}

CONSTEXPR_TEST(atomic, fences_and_kill_dependency) {
  hs::atomic_thread_fence(hs::memory_order_seq_cst);
  hs::atomic_signal_fence(hs::memory_order_acq_rel);
  CHECK_EQ(hs::kill_dependency(3), 3);
}

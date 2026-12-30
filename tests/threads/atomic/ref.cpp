// atomic_ref does with an ordinary object what atomic does with its own.
#include "check.hpp"

#include <headstart/atomic.hpp>

namespace hs = headstart;

CONSTEXPR_TEST(atomic_ref, values) {
  double value = 1.5;
  const hs::atomic_ref<double> ref(value);
  CHECK(ref.load() == 1.5 && ref == 1.5);
  ref.store(2.5);
  CHECK_EQ(value, 2.5);
  CHECK(ref.exchange(3.5) == 2.5 && (ref = 4.5) == 4.5);
  double expected = 4.5;
  CHECK(ref.compare_exchange_strong(expected, 5.5));
  CHECK(!ref.compare_exchange_strong(expected, 6.5, hs::memory_order_acquire,
                                     hs::memory_order_relaxed));
  while (!ref.compare_exchange_weak(expected, 7.5)) {
  }
  while (!ref.compare_exchange_weak(expected, 8.5, hs::memory_order_relaxed,
                                    hs::memory_order_relaxed)) {
  }
  ref.wait(7.5);
  ref.notify_one();
  ref.notify_all();
  CHECK_EQ(ref.fetch_add(1), 8.5);
  CHECK_EQ(ref -= 2, 7.5);
  CHECK(ref.is_lock_free() && ref.address() == &value);
}

CONSTEXPR_TEST(atomic_ref, whole_numbers) {
  short value = 12;
  const hs::atomic_ref ref(value);
  const hs::atomic_ref copy(ref);
  CHECK(ref.fetch_add(1) == 12 && copy.fetch_sub(2) == 13);
  CHECK(++ref == 12 && ref++ == 12 && --ref == 12 && ref-- == 12);
  CHECK((ref += 5) == 16 && (ref -= 1) == 15);
  CHECK(ref.fetch_and(14) == 15 && ref.fetch_or(1) == 14);
  CHECK(ref.fetch_xor(3) == 15 && (ref |= 3) == 15);
  CHECK((ref &= 6) == 6 && (ref ^= 5) == 3 && value == 3);
}

CONSTEXPR_TEST(atomic_ref, pointers) {
  int numbers[4] = {};
  int *value = numbers;
  const hs::atomic_ref ref(value);
  CHECK(ref.fetch_add(2) == numbers && ++ref == numbers + 3);
  CHECK(ref-- == numbers + 3 && (ref -= 2) == numbers && value == numbers);
}

namespace {
struct three_words {
  long numbers[3];
};
} // namespace

CONSTEXPR_TEST(atomic_ref, large_objects) {
  three_words value = {{1, 2, 3}};
  const hs::atomic_ref ref(value);
  ref.store({{4, 5, 6}});
  CHECK(value.numbers[2] == 6 && !ref.is_lock_free());
  CHECK_EQ(ref.exchange({{7, 8, 9}}).numbers[0], 4);
}

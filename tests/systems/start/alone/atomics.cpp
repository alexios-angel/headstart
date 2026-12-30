// Compilers for ARM call a function for each of these.
#include "alone.hpp"

template <class T> static void test_atomics() {
  constexpr int strong = __ATOMIC_SEQ_CST;
  constexpr T all = static_cast<T>(~T{0});
  T value = all;
  CHECK(__atomic_fetch_add(&value, T{6}, __ATOMIC_RELAXED) == all);
  CHECK(value == 5);
  CHECK(__atomic_fetch_sub(&value, T{1}, __ATOMIC_ACQUIRE) == 5 && value == 4);
  CHECK(__atomic_fetch_or(&value, T{3}, __ATOMIC_RELEASE) == 4 && value == 7);
  CHECK(__atomic_fetch_and(&value, T{5}, __ATOMIC_ACQ_REL) == 7 && value == 5);
  CHECK(__atomic_fetch_xor(&value, all, strong) == 5);
  CHECK(value == static_cast<T>(~T{5}));
  CHECK(__atomic_exchange_n(&value, T{8}, strong) == static_cast<T>(~T{5}));
  T expected = 7;
  CHECK(!__atomic_compare_exchange_n(&value, &expected, T{1}, false,
                                     __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE));
  CHECK(expected == 8 && value == 8);
  CHECK(__atomic_compare_exchange_n(&value, &expected, all, false, strong,
                                    __ATOMIC_RELAXED));
  CHECK(value == all);
  CHECK(__sync_fetch_and_add(&value, T{2}) == all && value == 1);
}

int main() {
  test_atomics<unsigned char>();
  test_atomics<unsigned short>();
  test_atomics<unsigned>();
  test_atomics<unsigned long>();
  return alone::wrong;
}

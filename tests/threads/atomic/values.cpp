// Reading, writing and exchanging values of every kind of type.
#include "check.hpp"

#include <headstart/atomic.hpp>

namespace hs = headstart;

namespace {

/// Everything that an atomic of each type can do, with two different values.
template <class T> constexpr void check_values(T one, T two) {
  hs::atomic<T> value{one};
  CHECK(value.load() == one);
  CHECK(static_cast<T>(value) == one);
  value.store(two);
  CHECK(value.load(hs::memory_order_acquire) == two);
  CHECK(value.exchange(one) == two);
  CHECK((value = two) == two);
  CHECK(value.exchange(one, hs::memory_order_relaxed) == two);

  T expected = two;
  CHECK(!value.compare_exchange_strong(expected, two));
  CHECK(expected == one && value.load() == one);
  CHECK(value.compare_exchange_strong(expected, two));
  CHECK(expected == one && value.load() == two);
  CHECK(!value.compare_exchange_weak(expected, one, hs::memory_order_acq_rel));
  CHECK(expected == two);
  while (!value.compare_exchange_weak(expected, one, hs::memory_order_release,
                                      hs::memory_order_relaxed)) {
  }
  CHECK(value.load() == one);
  value.wait(two);
  value.notify_one();
  value.notify_all();
}

enum class color : unsigned char { red, green };
struct point {
  short x, y;
  friend constexpr bool operator==(point a, point b) {
    return a.x == b.x && a.y == b.y;
  }
};
/// Too large for every processor.
struct large {
  int numbers[9];
  friend constexpr bool operator==(const large &a, const large &b) {
    return a.numbers[0] == b.numbers[0] && a.numbers[8] == b.numbers[8];
  }
};

} // namespace

CONSTEXPR_TEST(atomic, values_of_numbers) {
  check_values<bool>(true, false);
  check_values<char>('a', 'b');
  check_values<signed char>(-1, 1);
  check_values<unsigned short>(1, 65535);
  check_values<int>(-5, 7);
  check_values<unsigned long>(3, ~0UL);
  check_values<long long>(-1, 1LL << 40);
  check_values<char32_t>(U'a', U'b');
}
CONSTEXPR_TEST(atomic, values_of_floating_point) {
  check_values<float>(0.5F, -2.0F);
  check_values<double>(0.5, 1e300);
}
CONSTEXPR_TEST(atomic, values_of_other_types) {
  int numbers[2] = {};
  check_values<int *>(numbers, numbers + 1);
  check_values<const void *>(nullptr, numbers);
  check_values<color>(color::red, color::green);
  check_values<point>(point{1, 2}, point{1, 3});
  check_values<large>(large{{1}}, large{{2}});
}

// The bits decide, and not what == says.
#if defined(__has_builtin)
#if __has_builtin(__builtin_bit_cast)
CONSTEXPR_TEST(atomic, zeros_with_and_without_a_sign_are_different) {
  hs::atomic<double> value{0.0};
  double expected = -0.0;
  CHECK(!value.compare_exchange_strong(expected, 1.0));
  CHECK(value.compare_exchange_strong(expected, 1.0));
}
#endif
#endif

CONSTEXPR_TEST(atomic, begins_with_zero) {
  const hs::atomic<int> number;
  const hs::atomic<double> real;
  const hs::atomic<int *> pointer;
  CHECK(number == 0 && real == 0 && pointer == nullptr);
}

// No constant can use a volatile object.
TEST(atomic, volatile_objects) {
  volatile hs::atomic<int> value{3};
  CHECK((value = 4) == 4 && value == 4);
  value.store(5);
  CHECK(value.exchange(6) == 5 && value.load() == 6);
  int expected = 5;
  CHECK(!value.compare_exchange_strong(expected, 7) && expected == 6);
  CHECK(value.compare_exchange_strong(expected, 7, hs::memory_order_seq_cst,
                                      hs::memory_order_relaxed));
  while (!value.compare_exchange_weak(expected, 8)) {
  }
  while (!value.compare_exchange_weak(expected, 9, hs::memory_order_relaxed,
                                      hs::memory_order_relaxed)) {
  }
  value.wait(8);
  value.notify_one();
  value.notify_all();
  CHECK(value.is_lock_free() && value == 9);
}

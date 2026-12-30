// What only numbers and pointers can do.
#include "check.hpp"

#include <headstart/atomic.hpp>
#include <headstart/limits.hpp>

#include <atomic>

namespace hs = headstart;

namespace {

/// The same steps with any kind of atomic. The result has a trace of each.
template <class Atomic, class T> constexpr bool all_steps(T first, T with) {
  Atomic value{first};
  auto next = [](T a, long long b) { return static_cast<T>(a + b); };
  bool good = value.fetch_add(with) == first;
  T now = static_cast<T>(static_cast<unsigned long long>(first) +
                         static_cast<unsigned long long>(with));
  good = good && value.load() == now && value.fetch_sub(with) == now;
  good = good && value.load() == first;
  good = good && (value += T{1}) == next(first, 1) && value-- == next(first, 1);
  good = good && value++ == first && --value == first;
  good = good && ++value == next(first, 1) && (value -= T{1}) == first;
  good = good && value.fetch_and(with) == first;
  now = static_cast<T>(first & with);
  good = good && value.fetch_or(T{5}) == now;
  now = static_cast<T>(now | T{5});
  good = good && value.fetch_xor(first) == now;
  now = static_cast<T>(now ^ first);
  good = good && (value ^= T{9}) == static_cast<T>(now ^ T{9});
  good = good && (value |= T{2}) == static_cast<T>((now ^ T{9}) | T{2});
  good = good && (value &= T{3}) == static_cast<T>(((now ^ T{9}) | T{2}) & 3);
  return good;
}
template <class... T> constexpr void check_types() {
  (CHECK(all_steps<hs::atomic<T>>(T{12}, T{10})), ...);
  (CHECK(all_steps<hs::atomic<T>>(hs::numeric_limits<T>::lowest(), T{-1})),
   ...);
}

} // namespace

CONSTEXPR_TEST(atomic, whole_numbers) {
  check_types<signed char, short, int, long, long long>();
  CHECK(all_steps<hs::atomic<unsigned char>>(static_cast<unsigned char>(250),
                                             static_cast<unsigned char>(77)));
  CHECK(all_steps<hs::atomic<unsigned>>(12U, 0xffffffffU));
  CHECK(all_steps<hs::atomic<unsigned long long>>(12ULL, ~0ULL));
  CHECK(all_steps<hs::atomic<char16_t>>(u'a', u'b'));
}

CONSTEXPR_TEST(atomic, the_smallest_number_follows_the_largest) {
  hs::atomic<int> value{hs::numeric_limits<int>::max()};
  CHECK_EQ(++value, hs::numeric_limits<int>::min());
  CHECK_EQ(value.fetch_sub(1), hs::numeric_limits<int>::min());
  CHECK_EQ(value.load(), hs::numeric_limits<int>::max());
}

CONSTEXPR_TEST(atomic, floating_point) {
  hs::atomic<double> value{1.5};
  CHECK_EQ(value.fetch_add(2), 1.5);
  CHECK_EQ(value.fetch_sub(0.5, hs::memory_order_relaxed), 3.5);
  CHECK_EQ(value += 1, 4.0);
  CHECK_EQ(value -= 3, 1.0);
  hs::atomic<long double> wide{1};
  CHECK(wide.fetch_add(2) == 1 && wide == 3);
}

CONSTEXPR_TEST(atomic, pointers) {
  long numbers[5] = {};
  hs::atomic<long *> value{numbers};
  CHECK(value.fetch_add(3) == numbers && value == numbers + 3);
  CHECK(value.fetch_sub(1) == numbers + 3);
  CHECK((value += 2) == numbers + 4 && (value -= 3) == numbers + 1);
  CHECK(++value == numbers + 2 && value++ == numbers + 2);
  CHECK(--value == numbers + 2 && value-- == numbers + 2);
  CHECK(value == numbers + 1);
}

// No constant can use a volatile object.
TEST(atomic, volatile_numbers) {
  CHECK(all_steps<volatile hs::atomic<int>>(12, 10));
  CHECK(all_steps<volatile hs::atomic<unsigned char>>(
      static_cast<unsigned char>(12), static_cast<unsigned char>(250)));
  int numbers[3] = {};
  volatile hs::atomic<int *> pointer{numbers};
  CHECK(++pointer == numbers + 1 && pointer.fetch_sub(1) == numbers + 1);
  volatile hs::atomic<float> real{1};
  CHECK(real.fetch_add(1) == 1 && (real -= 0.5F) == 1.5F);
}

// The steps above are right for std as well.
TEST(atomic, whole_numbers_of_std) {
  CHECK(all_steps<std::atomic<int>>(12, 10));
  CHECK(all_steps<std::atomic<short>>(short{-32768}, short{-1}));
}

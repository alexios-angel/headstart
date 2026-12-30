// Several threads change one object at the same time, and nothing gets lost.
#include "check.hpp"
#include "threads/together.hpp"

#include <headstart/atomic.hpp>

namespace hs = headstart;

namespace {

constexpr int threads = 4;

/// Its nine numbers are always the same, unless somebody sees half a change.
struct large {
  int numbers[9];
  bool fits() const {
    int same = 0;
    for (const int number : numbers) {
      same += number == numbers[0] ? 1 : 0;
    }
    return same == 9;
  }
};
large all(int number) {
  large result{};
  for (int &each : result.numbers) {
    each = number;
  }
  return result;
}
struct two {
  long long a, b;
};
/// Adds one to each number, and says whether it only saw whole changes.
bool add_one(hs::atomic<large> &value) {
  large old = value.load(hs::memory_order_relaxed);
  while (!value.compare_exchange_weak(old, all(old.numbers[0] + 1))) {
  }
  return old.fits() && value.load().fits();
}

} // namespace

TEST(atomic, no_step_gets_lost) {
  const int rounds = check::times(20000);
  hs::atomic<int> up{0};
  hs::atomic<long long> down{0};
  hs::atomic<unsigned char> small{0};
  hs::atomic<double> real{0};
  hs::atomic<char *> place{nullptr};
  int ordinary = 0;
  check::together(threads, "counting", [&](int) {
    for (int i = 0; i < rounds; ++i) {
      ++up;
      down -= 2;
      small.fetch_add(1, hs::memory_order_relaxed);
      real += 0.5;
      place.fetch_add(3, hs::memory_order_acq_rel);
      hs::atomic_ref<int>(ordinary).fetch_sub(1, hs::memory_order_release);
    }
  });
  const int steps = threads * rounds;
  CHECK_EQ(up.load(), steps);
  CHECK_EQ(down.load(), -2LL * steps);
  CHECK(small.load() == static_cast<unsigned char>(steps));
  CHECK(real.load() == 0.5 * steps);
  CHECK(reinterpret_cast<hs::size_t>(place.load()) == hs::size_t{3} * steps);
  CHECK_EQ(ordinary, -steps);
}

TEST(atomic, no_bit_gets_lost) {
  hs::atomic<unsigned> bits{0xf0};
  int wrong[threads] = {};
  check::together(threads, "changing bits", [&](int number) {
    const unsigned mine = 1U << number;
    for (int i = 0; i < check::times(20000); ++i) {
      wrong[number] += (bits.fetch_or(mine) & mine) == 0 ? 0 : 1;
      wrong[number] += (bits.fetch_and(~mine) & mine) != 0 ? 0 : 1;
      wrong[number] += (bits.fetch_xor(mine) & mine) == 0 ? 0 : 1;
      wrong[number] += ((bits ^= mine) & mine) == 0 ? 0 : 1;
    }
  });
  CHECK_EQ(bits.load(), 0xf0U);
  CHECK_EQ(wrong[0] + wrong[1] + wrong[2] + wrong[3], 0);
}

TEST(atomic, nobody_sees_half_a_change) {
  hs::atomic<large> value{all(0)};
  hs::atomic<two> pair{two{0, 0}};
  int halves[threads] = {};
  const int rounds = check::times(5000);
  check::together(threads, "changing a large object", [&](int number) {
    for (int i = 0; i < rounds; ++i) {
      halves[number] += add_one(value) ? 0 : 1;
      pair.store({i, i});
      const two now = pair.exchange({-i, -i});
      halves[number] += now.a == now.b ? 0 : 1;
    }
  });
  CHECK_EQ(value.load().numbers[0], threads * rounds);
  CHECK_EQ(halves[0] + halves[1] + halves[2] + halves[3], 0);
}

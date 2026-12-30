// What one thread sees of the things that another one did. Two threads meet, do
// something at the same moment, and look for what no order allows.
#include "check.hpp"
#include "threads/together.hpp"

#include <headstart/atomic.hpp>

namespace hs = headstart;

namespace {

/// Three numbers, each in a line of the cache for itself.
struct cell {
  alignas(64) hs::atomic<int> x{0};
  alignas(64) hs::atomic<int> y{0};
  alignas(64) hs::atomic<int> arrived{0};
};

/// Both threads leave this at the same moment.
void meet(hs::atomic<int> &arrived, int all) {
  ++arrived;
  for (int looks = 0; arrived.load() < all; ++looks) {
    looks < 1000 ? hs::detail::arch::relax() : hs::detail::system::give_way();
  }
}

/// Has two threads call act(mine, other) at the same moment, where the numbers
/// change places for the second one. Says how often wrong(found by the first
/// one, found by the second one) was true.
template <class Act, class Wrong>
int count(const char *what, Act act, Wrong wrong) {
  cell all;
  int found[2] = {};
  int result = 0;
  const auto play = [&](int number, int round) {
    meet(all.arrived, 4 * round + 2);
    found[number] = number == 0 ? act(all.x, all.y) : act(all.y, all.x);
    meet(all.arrived, 4 * round + 4);
    if (number == 0) {
      result += wrong(found[0], found[1]) ? 1 : 0;
      all.x.store(0, hs::memory_order_relaxed);
      all.y.store(0, hs::memory_order_relaxed);
    }
  };
  const int rounds = check::times(20000);
  check::together(2, what, [&](int number) {
    check::stay_on(number);
    for (int round = 0; round < rounds; ++round) {
      play(number, round);
    }
  });
  return result;
}

/// Whether QEMU plays an arm64 processor. There a load may pass the store
/// before it, for std::atomic as well: it does nothing between `stlr` and
/// `ldar`. A real processor has the number of its maker in this place.
bool loads_pass_stores() {
  unsigned long maker = 1;
#ifdef __aarch64__
  __asm__("mrs %0, midr_el1\n lsr %0, %0, #24" : "=r"(maker));
#endif
  return maker == 0;
}

constexpr auto both_nothing = [](int a, int b) { return a == 0 && b == 0; };

using number = hs::atomic<int>;

} // namespace

// Each thread writes one number and reads the other one. If both find nothing,
// one of them has read before its own number was there for the other one.
TEST(atomic, a_store_is_there_before_the_next_load) {
  const auto by_store = [](number &mine, number &other) {
    mine.store(1);
    return other.load();
  };
  if (!loads_pass_stores()) {
    CHECK_EQ(count("store, load", by_store, both_nothing), 0);
  }
  const auto by_exchange = [](number &mine, number &other) {
    mine.exchange(1);
    return other.load();
  };
  CHECK_EQ(count("exchange, load", by_exchange, both_nothing), 0);
  const auto by_sum = [](number &mine, number &other) {
    ++mine;
    return other.fetch_add(0);
  };
  CHECK_EQ(count("++, fetch_add", by_sum, both_nothing), 0);
  const auto by_fence = [](number &mine, number &other) {
    mine.store(1, hs::memory_order_relaxed);
    hs::atomic_thread_fence(hs::memory_order_seq_cst);
    return other.load(hs::memory_order_relaxed);
  };
  CHECK_EQ(count("store, fence, load", by_fence, both_nothing), 0);
}

// Each thread writes both numbers, and reads them the other way round. Who sees
// the second one, has to see the first one, too.
TEST(atomic, what_was_written_first_is_seen_first) {
  const auto second_only = [](int a, int b) { return a == 2 || b == 2; };
  const auto by_order = [](number &mine, number &other) {
    if (&mine < &other) {
      mine.store(1, hs::memory_order_relaxed);
      other.store(2, hs::memory_order_release);
      return 0;
    }
    const int second = mine.load(hs::memory_order_acquire);
    return second + other.load(hs::memory_order_relaxed);
  };
  CHECK_EQ(count("release, acquire", by_order, second_only), 0);
  const auto by_fence = [](number &mine, number &other) {
    if (&mine < &other) {
      mine.store(1, hs::memory_order_relaxed);
      hs::atomic_thread_fence(hs::memory_order_release);
      other.store(2, hs::memory_order_relaxed);
      return 0;
    }
    const int second = mine.load(hs::memory_order_relaxed);
    hs::atomic_thread_fence(hs::memory_order_acquire);
    return second + other.load(hs::memory_order_relaxed);
  };
  CHECK_EQ(count("release fence, acquire fence", by_fence, second_only), 0);
}

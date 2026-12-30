// Threads that work in phases.
#include "check.hpp"
#include "threads/times.hpp"

#include <headstart/barrier.hpp>

namespace hs = headstart;

static_assert(hs::barrier<>::max() >= 0x7fffffff);
static_assert(!__is_constructible(hs::barrier<>, const hs::barrier<> &));
static_assert(sizeof(hs::barrier<>) == 3 * sizeof(int));

namespace {
struct count_phases {
  int *phases;
  constexpr void operator()() const noexcept { ++*phases; }
};
} // namespace

CONSTEXPR_TEST(barrier, one_thread_completes_each_phase) {
  int phases = 0;
  hs::barrier<count_phases> alone(1, count_phases{&phases});
  alone.arrive_and_wait();
  alone.arrive_and_wait();
  CHECK_EQ(phases, 2);
  alone.wait(alone.arrive());
  CHECK_EQ(phases, 3);
  alone.arrive_and_drop();
  CHECK_EQ(phases, 4);
}

CONSTEXPR_TEST(barrier, one_thread_can_arrive_for_others) {
  int phases = 0;
  hs::barrier<count_phases> three(3, count_phases{&phases});
  auto first = three.arrive();
  CHECK_EQ(phases, 0);
  auto rest = three.arrive(2);
  CHECK_EQ(phases, 1);
  three.wait(static_cast<decltype(first) &&>(first));
  three.wait(static_cast<decltype(rest) &&>(rest));
  // From here on it is only two.
  three.arrive_and_drop();
  static_cast<void>(three.arrive(2));
  CHECK_EQ(phases, 2);
  static_cast<void>(three.arrive(2));
  CHECK_EQ(phases, 3);
}

/// Each thread writes a number of its own, and in the next phase reads those of
/// the others.
struct table {
  static constexpr int threads = 4;
  int numbers[threads] = {};
  int wrong = 0;

  template <class Barrier> void work(Barrier &end, int me, int rounds) {
    for (int phase = 1; phase <= rounds; ++phase) {
      numbers[me] = phase;
      end.arrive_and_wait();
      for (const int number : numbers) {
        check::count_if(wrong, number != phase);
      }
      end.wait(end.arrive());
    }
  }
};
TEST(barrier, nobody_starts_the_next_phase_too_early) {
  table one;
  int phases = 0;
  const auto count = [&]() noexcept { ++phases; };
  hs::barrier end(table::threads, count);
  const int rounds = check::times(5000);
  check::together(table::threads, "a barrier for four",
                  [&](int me) { one.work(end, me, rounds); });
  CHECK_EQ(one.wrong, 0);
  CHECK_EQ(phases, 2 * rounds);
}

TEST(barrier, wakes_everybody_who_sleeps) {
  hs::barrier end(4);
  int through = 0;
  check::together(4, "a barrier with a late thread", [&](int number) {
    usleep(number == 0 ? 30000 : 0);
    end.arrive_and_wait();
    check::count_if(through, true);
  });
  CHECK_EQ(through, 4);
}

TEST(barrier, a_thread_that_waits_does_not_work) {
  hs::barrier end(2);
  CHECK(check::sleeps_until(
      "a barrier for two", [&] { end.arrive_and_wait(); },
      [&] { end.arrive_and_wait(); }));
}

// One thread after the other leaves. The rest goes on without them.
TEST(barrier, threads_can_leave) {
  int phases = 0;
  const auto count = [&]() noexcept { ++phases; };
  hs::barrier end(4, count);
  check::together(4, "a barrier that threads leave", [&](int number) {
    for (int phase = 0; phase < 1000 * number; ++phase) {
      end.arrive_and_wait();
    }
    end.arrive_and_drop();
  });
  CHECK_EQ(phases, 3001);
}

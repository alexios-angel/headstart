#ifndef HEADSTART_TESTS_THREADS_TIMES_HPP
#define HEADSTART_TESTS_THREADS_TIMES_HPP

/// \file
/// As much of <chrono> as something that waits looks at, for compilers that
/// can't read that header in newer standards.

#include "together.hpp"

#include <sys/resource.h>

#include <headstart/detail/target.hpp>

namespace check {

/// Without a system there is no clock, and no thread can sleep.
#ifdef HEADSTART_KNOWS_SYSTEM
inline constexpr bool has_system = true;
#else
inline constexpr bool has_system = false;
#endif

/// What the system has done for this thread so far.
struct effort {
  long long nanoseconds;
  long sleeps; ///< -1 if the system doesn't count them.

  static effort now() {
    timespec work{};
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &work);
#ifdef RUSAGE_THREAD
    rusage used{};
    getrusage(RUSAGE_THREAD, &used);
    return {work.tv_sec * 1000000000LL + work.tv_nsec, used.ru_nvcsw};
#else
    return {work.tv_sec * 1000000000LL + work.tv_nsec, -1};
#endif
  }
};
/// One thread waits in `wait`, and another one ends that with `act` after a
/// while. Says whether the first one has slept, and hardly worked.
template <class Wait, class Act>
bool sleeps_until(const char *what, Wait wait, Act act) {
  effort before{};
  effort after{};
  check::together(2, what, [&](int number) {
    if (number == 0) {
      before = effort::now();
      wait();
      after = effort::now();
    } else {
      usleep(60000);
      act();
    }
  });
  const bool slept = after.sleeps == -1 || after.sleeps > before.sleeps;
  return !has_system ||
         (slept && after.nanoseconds - before.nanoseconds < 20000000);
}
/// Whether something lasted as long as it should, and not very much longer. On
/// a machine with much to do a thread may have to wait for a processor.
inline bool lasted(double seconds, double least) {
  return !has_system || (seconds >= least && seconds < 5);
}

template <class Number, long long Num, long long Den> struct duration {
  using rep = Number;
  struct period {
    static constexpr long long num = Num;
    static constexpr long long den = Den;
  };
  Number number{};
  [[nodiscard]] constexpr Number count() const { return number; }
};
using nanoseconds = duration<long long, 1, 1000000000>;
using milliseconds = duration<int, 1, 1000>;
using seconds_in_parts = duration<double, 1, 1>;
using hours = duration<long long, 3600, 1>;

/// A clock whose time somebody can set. It starts with the time of the system.
struct clock {
  using duration = nanoseconds;
  struct time_point {
    using clock = check::clock;
    using duration = nanoseconds;
    using rep = duration::rep;
    using period = duration::period;
    long long at = 0;
    friend constexpr duration operator-(time_point a, time_point b) {
      return {a.at - b.at};
    }
    friend constexpr bool operator<(time_point a, time_point b) {
      return a.at < b.at;
    }
  };
  static inline long long put_forward = 0;
  static inline long long next_step = 0;

  static time_point now() {
    const long long step = __atomic_exchange_n(&next_step, 0, __ATOMIC_RELAXED);
    return {static_cast<long long>(seconds() * 1e9) +
            __atomic_fetch_add(&put_forward, step, __ATOMIC_RELAXED)};
  }
  /// Somebody sets the clock right after the next one has looked at it.
  static void set_after_a_look(int thousandths) {
    __atomic_store_n(&next_step, thousandths * 1000000LL, __ATOMIC_RELAXED);
  }
  /// The moment that comes after so many milliseconds.
  static time_point in(int thousandths) {
    return {now().at + thousandths * 1000000LL};
  }
};

} // namespace check

#endif

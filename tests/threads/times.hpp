#ifndef HEADSTART_TESTS_THREADS_TIMES_HPP
#define HEADSTART_TESTS_THREADS_TIMES_HPP

/// \file
/// As much of <chrono> as something that waits looks at, for compilers that
/// can't read that header in newer standards.

#include "together.hpp"

#ifdef __APPLE__
#include <mach/mach.h>
#else
#include <sys/syscall.h>
#endif

#include <headstart/detail/target.hpp>

namespace check {

/// Without a system there is no clock, and no thread can sleep.
#ifdef HEADSTART_KNOWS_SYSTEM
inline constexpr bool has_system = true;
#else
inline constexpr bool has_system = false;
#endif

/// The number that the system has for this thread.
inline long this_thread() {
#ifdef __linux__
  return syscall(SYS_gettid);
#elif defined(__APPLE__)
  return pthread_mach_thread_np(pthread_self());
#else
  return 0;
#endif
}
/// Whether a thread of this program sleeps at the moment, as the system sees
/// it.
#ifdef __APPLE__
inline bool is_asleep(long thread) {
  thread_basic_info about{};
  mach_msg_type_number_t size = THREAD_BASIC_INFO_COUNT;
  return thread_info(static_cast<thread_act_t>(thread), THREAD_BASIC_INFO,
                     reinterpret_cast<thread_info_t>(&about),
                     &size) == KERN_SUCCESS &&
         about.run_state == TH_STATE_WAITING;
}
#else
inline bool is_asleep(long thread) {
  char path[64];
  std::snprintf(path, sizeof(path), "/proc/self/task/%ld/stat", thread);
  std::FILE *const file = std::fopen(path, "r");
  if (file == nullptr) {
    return false;
  }
  char state = '?';
  const int found = std::fscanf(file, "%*d (%*[^)]) %c", &state);
  std::fclose(file);
  return found == 1 && state == 'S';
}
#endif
/// Looks at a thread again and again, until it was asleep ten times in a row.
/// One that only looks busily for something never is.
inline bool falls_asleep(const long &thread) {
  int looks = 0;
  const double end = check::seconds() + 5;
  while (looks < 10 && check::seconds() < end) {
    usleep(1000);
    const long number = __atomic_load_n(&thread, __ATOMIC_RELAXED);
    looks = number != 0 && check::is_asleep(number) ? looks + 1 : 0;
  }
  return looks == 10;
}
/// One thread waits in `wait`, and another one ends that with `act` when the
/// first one sleeps. Says whether it ever did.
template <class Wait, class Act>
bool sleeps_until(const char *what, Wait wait, Act act) {
  long waiting = 0;
  bool slept = false;
  check::together(2, what, [&](int number) {
    if (number == 0) {
      __atomic_store_n(&waiting, check::this_thread(), __ATOMIC_RELAXED);
      wait();
      return;
    }
    usleep(1000);
    slept = !has_system || check::falls_asleep(waiting);
    act();
  });
  return slept;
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
  static inline int looks_until_then = 0;

  static time_point now() {
    const bool then =
        __atomic_fetch_sub(&looks_until_then, 1, __ATOMIC_ACQUIRE) == 1;
    return {static_cast<long long>(seconds() * 1e9) +
            __atomic_fetch_add(&put_forward, then ? next_step : 0,
                               __ATOMIC_RELAXED)};
  }
  /// Somebody sets the clock right after the next look at it, or a later one.
  static void set_after_a_look(int thousandths, int look = 1) {
    next_step = thousandths * 1000000LL;
    __atomic_store_n(&looks_until_then, look, __ATOMIC_RELEASE);
  }
  /// The moment that comes after so many milliseconds.
  static time_point in(int thousandths) {
    return {now().at + thousandths * 1000000LL};
  }
};

} // namespace check

#endif

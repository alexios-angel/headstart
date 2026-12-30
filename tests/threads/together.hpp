#ifndef HEADSTART_TESTS_THREADS_TOGETHER_HPP
#define HEADSTART_TESTS_THREADS_TOGETHER_HPP

/// \file
/// Several threads for one test. They come from the system and not from
/// <thread>, which some versions of clang can't read in newer standards.
///
/// Check what they found when they are done: a CHECK in a thread may get lost.

#include <pthread.h>
#include <time.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <vector>

#include <headstart/detail/processor.hpp>

namespace check {

/// How often a test repeats something: as often as it says, or a hundred times
/// as often with HEADSTART_TIMES=100 in the environment.
inline int times(int usual) {
  const char *const more = std::getenv("HEADSTART_TIMES");
  return more == nullptr ? usual : usual * std::atoi(more);
}

inline double seconds() {
  timespec now{};
  clock_gettime(CLOCK_MONOTONIC, &now);
  return static_cast<double>(now.tv_sec) +
         static_cast<double>(now.tv_nsec) * 1e-9;
}

/// Counts something, if it is so. Several threads can count the same thing.
inline void count_if(int &many, bool so) {
  __atomic_fetch_add(&many, so ? 1 : 0, __ATOMIC_RELAXED);
}

/// Keeps a thread on a processor of its own. Two threads on different ones see
/// what a weak order does, and on the same one they never do. Each program has
/// other ones, because many of them may run at the same time.
inline void stay_on(int number) {
#ifdef __linux__
  cpu_set_t only;
  CPU_ZERO(&only);
  CPU_SET((getpid() + number) % sysconf(_SC_NPROCESSORS_ONLN), &only);
  pthread_setaffinity_np(pthread_self(), sizeof(only), &only);
#else
  static_cast<void>(number);
#endif
}

/// Looks again and again, until something is so. After a thousand looks it
/// sleeps in between, because the other thread may need the processor.
/// sched_yield() would give it to all others first, and on a full machine that
/// takes some hundred times as long.
template <class So> void until(const So &so) {
  for (int looks = 0; !so(); ++looks) {
    if (looks < 1000) {
      headstart::detail::arch::relax();
    } else {
      usleep(50);
    }
  }
}

/// What the threads of one test have in common.
template <class Act> struct team {
  Act &act;
  int size;
  int ready = 0;
  int done = 0;
};
template <class Act> struct member {
  team<Act> *of;
  int number;
  pthread_t thread;

  static void *run(void *self) {
    const auto *me = static_cast<member *>(self);
    __atomic_fetch_add(&me->of->ready, 1, __ATOMIC_ACQ_REL);
    check::until([all = me->of] {
      return __atomic_load_n(&all->ready, __ATOMIC_ACQUIRE) == all->size;
    });
    me->of->act(me->number);
    __atomic_fetch_add(&me->of->done, 1, __ATOMIC_ACQ_REL);
    return nullptr;
  }
};

/// Calls act(0), act(1) and so on, each in a thread of its own, and all at the
/// same moment. After a minute the program ends, and says what it waited for.
/// If tests repeat more, they have more time.
template <class Act> void together(int count, const char *what, Act act) {
  team<Act> all{act, count};
  std::vector<member<Act>> members;
  for (int i = 0; i < count; ++i) {
    members.push_back({&all, i, {}});
  }
  for (member<Act> &one : members) {
    if (pthread_create(&one.thread, nullptr, one.run, &one) != 0) {
      std::printf("no thread for: %s\n", what);
      _exit(1);
    }
  }
  const double end = check::seconds() + check::times(60);
  while (__atomic_load_n(&all.done, __ATOMIC_ACQUIRE) != count) {
    if (check::seconds() > end) {
      std::printf("it takes too long, %d of %d threads still wait: %s\n",
                  count - __atomic_load_n(&all.done, __ATOMIC_ACQUIRE), count,
                  what);
      std::fflush(stdout);
      _exit(1);
    }
    usleep(50);
  }
  for (member<Act> &one : members) {
    pthread_join(one.thread, nullptr);
  }
}

/// Calls act() so many times, but not again after a second.
///
/// Threads that take turns wait for a processor in each round when others want
/// it, too. A round of a microsecond may take some milliseconds then, so a call
/// should play only a hundred of them.
template <class Act> void again(int count, const Act &act) {
  const double end = check::seconds() + check::times(1);
  for (int i = check::times(count); i != 0 && check::seconds() < end; --i) {
    act();
  }
}
/// A hundred rounds of meet(), beginning with one of them.
template <class Act>
void meet_a_while(int from, const char *what, const Act &act) {
  check::together(2, what, [&](int number) {
    check::stay_on(number);
    for (int round = from; round < from + 100; ++round) {
      act(number, round);
    }
  });
}
/// Two threads on two processors call act(0, round) and act(1, round), round
/// after round, and may wait for each other in each of them.
template <class Act> void meet(const char *what, const Act &act) {
  int from = 0;
  check::again(200, [&] {
    check::meet_a_while(from, what, act);
    from += 100;
  });
}

/// Counts itself, and wants a processor all the time until something is over.
inline void work_until(const bool &over, int &working) {
  __atomic_fetch_add(&working, 1, __ATOMIC_RELAXED);
  while (!__atomic_load_n(&over, __ATOMIC_RELAXED)) {
  }
}
/// How many seconds the fastest of five parts with twenty turns took. The
/// others may take longer: a full machine stops all threads of a test now and
/// then.
template <class Turn> double fastest_part(const Turn &turn) {
  double fastest = 1e9;
  for (int part = 0; part < 5; ++part) {
    const double begin = check::seconds();
    for (int round = 0; round < 20; ++round) {
      turn();
    }
    const double took = check::seconds() - begin;
    fastest = took < fastest ? took : fastest;
  }
  return fastest;
}
/// Whether two threads can take turns 100 times a second while eight others
/// want the same processor all the time. turn(0) and turn(1) wait until it is
/// this thread's turn, and give it to the other one then.
///
/// A thread that sleeps while it waits needs some ten thousandths of a second
/// for a round. One that only makes way for others gets the processor again
/// when all of them had their time, and manages twenty rounds.
template <class Turn>
bool take_turns_in_a_crowd(const char *what, const Turn &turn) {
  bool over = false;
  int working = 0;
  double needed[2] = {};
  check::together(10, what, [&](int number) {
    check::stay_on(0);
    if (number > 1) {
      check::work_until(over, working);
      return;
    }
    while (__atomic_load_n(&working, __ATOMIC_RELAXED) != 8) {
      usleep(50);
    }
    needed[number] = check::fastest_part([&] { turn(number); });
    if (number == 1) { // It has the last turn.
      __atomic_store_n(&over, true, __ATOMIC_RELAXED);
    }
  });
  return needed[0] < 0.2 && needed[1] < 0.2;
}

} // namespace check

#endif

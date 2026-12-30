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
#include <vector>

namespace check {

inline double seconds() {
  timespec now{};
  clock_gettime(CLOCK_MONOTONIC, &now);
  return static_cast<double>(now.tv_sec) +
         static_cast<double>(now.tv_nsec) * 1e-9;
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
    while (__atomic_load_n(&me->of->ready, __ATOMIC_ACQUIRE) != me->of->size) {
      sched_yield();
    }
    me->of->act(me->number);
    __atomic_fetch_add(&me->of->done, 1, __ATOMIC_ACQ_REL);
    return nullptr;
  }
};

/// Calls act(0), act(1) and so on, each in a thread of its own, and all at the
/// same moment. After a minute the program ends, and says what it waited for.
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
  const double end = check::seconds() + 60;
  while (__atomic_load_n(&all.done, __ATOMIC_ACQUIRE) != count) {
    if (check::seconds() > end) {
      std::printf("after a minute %d of %d threads still wait: %s\n",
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

} // namespace check

#endif

// Threads that really run at the same time.
#include "check.hpp"
#include "threads/times.hpp"

#include <headstart/bit.hpp>
#include <headstart/detail/reference_wrapper.hpp>
#include <headstart/memory.hpp>
#include <headstart/thread.hpp>

#include <csignal>

namespace hs = headstart;

TEST(thread, knows_its_number) {
  hs::thread::id inside;
  hs::thread worker([&] { inside = hs::this_thread::get_id(); });
  const hs::thread::id number = worker.get_id();
  CHECK(number == hs::thread::id(worker.native_handle()));
  worker.join();
  CHECK(inside == number);
  CHECK(inside != hs::this_thread::get_id());
  CHECK(hs::this_thread::get_id() != hs::thread::id());
  CHECK(hs::this_thread::get_id() ==
        hs::thread::id(hs::bit_cast<hs::size_t>(pthread_self())));
}

/// Waits until all threads are here.
static void meet(int &here, int all) {
  __atomic_fetch_add(&here, 1, __ATOMIC_ACQ_REL);
  while (__atomic_load_n(&here, __ATOMIC_ACQUIRE) < all) {
    hs::this_thread::yield();
  }
}
// If they ran one after the other, each would wait for ever.
TEST(thread, all_run_at_the_same_time) {
  int here = 0;
  check::together(1, "threads that wait for each other", [&](int) {
    hs::thread workers[8];
    for (hs::thread &worker : workers) {
      worker = hs::thread([&here] { meet(here, 8); });
    }
    for (hs::thread &worker : workers) {
      worker.join();
    }
  });
  CHECK_EQ(here, 8);
}

namespace {

/// Counts its copies, and in which thread each of them ended.
struct counted {
  int *alive;
  hs::thread::id *ended_in;
  counted(int &count, hs::thread::id &where) : alive(&count), ended_in(&where) {
    ++*alive;
  }
  counted(const counted &other) : alive(other.alive), ended_in(other.ended_in) {
    ++*alive;
  }
  counted &operator=(const counted &) = delete;
  ~counted() {
    --*alive;
    *ended_in = hs::this_thread::get_id();
  }
  void operator()(const counted & /*argument*/) const {}
};

} // namespace

TEST(thread, copies_live_as_long_as_the_function) {
  int alive = 0;
  hs::thread::id where;
  {
    const counted original(alive, where);
    hs::thread worker(original, original);
    const hs::thread::id number = worker.get_id();
    worker.join();
    CHECK_EQ(alive, 1);
    CHECK(where == number);
  }
  CHECK_EQ(alive, 0);
}

TEST(thread, takes_what_can_only_be_moved_and_changes_what_is_wrapped) {
  int result = 0;
  auto number = hs::make_unique<int>(7);
  hs::thread worker(
      [](const hs::unique_ptr<int> &from, int &to) { to = *from; },
      static_cast<hs::unique_ptr<int> &&>(number), hs::ref(result));
  worker.join();
  CHECK_EQ(result, 7);
  CHECK(number == nullptr);
}

// Each waits for the other one, so detach() may not wait for the thread.
TEST(thread, goes_on_alone_when_it_is_detached) {
  int detached = 0;
  int done = 0;
  check::together(1, "a detached thread", [&](int) {
    hs::thread worker([&] {
      meet(detached, 2);
      __atomic_store_n(&done, 1, __ATOMIC_RELEASE);
    });
    worker.detach();
    CHECK(!worker.joinable());
    meet(detached, 2);
    check::until([&] { return __atomic_load_n(&done, __ATOMIC_ACQUIRE) != 0; });
  });
  CHECK_EQ(done, 1);
}

/// Those that this program may use. In a container that can be fewer.
static long processors() {
#ifdef __linux__
  cpu_set_t mine;
  CPU_ZERO(&mine);
  sched_getaffinity(0, sizeof(mine), &mine);
  return CPU_COUNT(&mine);
#else
  return sysconf(_SC_NPROCESSORS_ONLN);
#endif
}
TEST(thread, counts_the_processors) {
#ifdef HEADSTART_KNOWS_SYSTEM
  CHECK_EQ(hs::thread::hardware_concurrency(),
           static_cast<unsigned>(processors()));
#endif
  CHECK_EQ(hs::jthread::hardware_concurrency(),
           hs::thread::hardware_concurrency());
}

TEST(this_thread, sleeps_as_long_as_it_should) {
  double begin = check::seconds();
  hs::this_thread::sleep_for(check::milliseconds{20});
  CHECK(check::lasted(check::seconds() - begin, 0.02));
  begin = check::seconds();
  hs::this_thread::sleep_for(check::seconds_in_parts{0.02});
  CHECK(check::lasted(check::seconds() - begin, 0.02));
  begin = check::seconds();
  hs::this_thread::sleep_for(check::milliseconds{-1});
  hs::this_thread::sleep_until(check::clock::time_point{1});
  CHECK(check::seconds() - begin < 5);
}

// A signal wakes a thread that sleeps, and then it has to sleep on. signal()
// would ask Linux to do that itself.
TEST(this_thread, sleeps_as_long_beside_signals) {
  struct sigaction wakes = {};
  wakes.sa_handler = [](int) {};
  sigaction(SIGUSR1, &wakes, nullptr);
  double slept = 0;
  const pthread_t sleeper = pthread_self();
  hs::jthread disturbs([sleeper](const hs::stop_token &token) {
    while (!token.stop_requested()) {
      pthread_kill(sleeper, SIGUSR1);
      usleep(1000);
    }
  });
  slept -= check::seconds();
  hs::this_thread::sleep_for(check::milliseconds{30});
  slept += check::seconds();
  CHECK(check::lasted(slept, 0.03));
}

// Somebody sets the clock back when the thread has just looked how long it has
// to sleep. So the moment isn't there yet after that time.
TEST(this_thread, sleeps_until_the_clock_of_the_moment_is_there) {
  const double begin = check::seconds();
  const auto end = check::clock::in(20);
  check::clock::set_after_a_look(-20, 2);
  hs::this_thread::sleep_until(end);
  CHECK(!(check::clock::now() < end));
  CHECK(check::lasted(check::seconds() - begin, 0.0399));
  check::clock::put_forward = 0;
}

TEST(this_thread, does_not_work_while_it_sleeps) {
  CHECK(check::sleeps_until(
      "a thread that sleeps for a second",
      [] { hs::this_thread::sleep_for(check::seconds_in_parts{1}); }, [] {}));
}

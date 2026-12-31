// Threads that can't begin, or that nobody can join.
#include "check.hpp"
#include "threads/together.hpp"

#include <headstart/memory.hpp>
#include <headstart/system_error.hpp>
#include <headstart/thread.hpp>

#include <sys/resource.h>

namespace hs = headstart;

#if HEADSTART_EXCEPTIONS
/// The error that an act throws, or none.
template <class Act> static hs::error_code error_of(Act act) {
  try {
    act();
  } catch (const hs::system_error &error) {
    return error.code();
  }
  return {};
}

TEST(thread, cannot_be_joined_twice) {
  hs::thread none;
  CHECK(error_of([&] { none.join(); }) == hs::errc::invalid_argument);
  CHECK(error_of([&] { none.detach(); }) == hs::errc::invalid_argument);
  hs::thread worker([] {});
  worker.join();
  CHECK(error_of([&] { worker.join(); }) == hs::errc::invalid_argument);
}

TEST(thread, cannot_wait_for_itself) {
  hs::error_code error;
  int ready = 0;
  hs::thread worker;
  worker = hs::thread([&] {
    check::until(
        [&] { return __atomic_load_n(&ready, __ATOMIC_ACQUIRE) == 1; });
    error = error_of([&] { worker.join(); });
    __atomic_store_n(&ready, 2, __ATOMIC_RELEASE);
  });
  __atomic_store_n(&ready, 1, __ATOMIC_RELEASE);
  check::until([&] { return __atomic_load_n(&ready, __ATOMIC_ACQUIRE) == 2; });
  CHECK(error == hs::errc::resource_deadlock_would_occur);
  CHECK(worker.joinable());
  worker.join();
}

// The limit doesn't hold for root. On macOS it counts programs, not threads.
#ifdef __linux__
TEST(thread, says_so_if_the_system_has_none_left) {
  if (geteuid() == 0) {
    return;
  }
  rlimit usual{};
  getrlimit(RLIMIT_NPROC, &usual);
  rlimit none = usual;
  none.rlim_cur = 0;
  setrlimit(RLIMIT_NPROC, &none);
  const auto runs = hs::make_shared<int>(0);
  const hs::error_code error =
      error_of([&] { hs::thread([runs] { ++*runs; }).join(); });
  setrlimit(RLIMIT_NPROC, &usual);
  CHECK(error == hs::errc::resource_unavailable_try_again);
  CHECK_EQ(*runs, 0);
  CHECK_EQ(runs.use_count(), 1);
}
#endif
#endif

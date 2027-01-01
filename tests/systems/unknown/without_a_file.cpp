// What is there for a system that has no file yet: threads wait for each other
// all the same. A program without a C library can't do much there, but
// compilers have to be able to read its parts.
#include "check.hpp"
#include "threads/together.hpp"

#include <cerrno>

#ifdef __APPLE__
// A system that nobody knows is asked for errno by the name that it has on
// Linux. The library of a Mac has another one.
extern "C" int *__errno_location() { return &errno; }
#endif

#undef __linux__
#undef __APPLE__
#include <headstart/condition_variable.hpp>
#include <headstart/detail/start_memory.hpp>
#include <headstart/detail/start_output.hpp>
#include <headstart/mutex.hpp>

#include "threads/times.hpp"

#ifdef HEADSTART_KNOWS_SYSTEM
#error "This has to be read as if nobody knew the system."
#endif

namespace hs = headstart;
namespace detail = headstart::detail;

TEST(unknown_system, has_no_memory_and_no_output) {
  CHECK(detail::system::get_pages(4096) == nullptr);
  CHECK(!detail::start::write_line(detail::system::standard_file(1), "text"));
  CHECK_EQ(detail::system::count_processors(), 0);
}

TEST(unknown_system, two_threads_take_turns) {
  hs::mutex lock;
  hs::condition_variable changed;
  int turn = 0;
  check::together(2, "a condition variable without a system", [&](int me) {
    for (int i = 0; i < 20; ++i) {
      hs::unique_lock<hs::mutex> hold(lock);
      changed.wait(hold, [&] { return turn % 2 == me; });
      ++turn;
      changed.notify_all();
    }
  });
  CHECK_EQ(turn, 40);
}

TEST(unknown_system, a_wait_with_an_end_ends) {
  hs::mutex lock;
  hs::condition_variable changed;
  hs::unique_lock<hs::mutex> hold(lock);
  CHECK(!changed.wait_for(hold, check::milliseconds{1}, [] { return false; }));
}

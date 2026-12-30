// Threads where there is no C library that has them.
#include "alone.hpp"
#include <headstart/condition_variable.hpp>
#include <headstart/thread.hpp>

namespace hs = headstart;
namespace sys = alone::sys;

namespace {

void count(int &number, int more) {
  __atomic_fetch_add(&number, more, __ATOMIC_RELAXED);
}
void wait_for(const int &number, int wanted) {
  while (__atomic_load_n(&number, __ATOMIC_ACQUIRE) != wanted) {
    hs::this_thread::yield();
  }
}

/// Says at the end of its thread which number it had.
int ended = 0;
struct last_words {
  int number = 0;
  ~last_words() { count(ended, number); }
};
alignas(256) thread_local int wide = 5;
thread_local last_words last;

/// Eight threads are here at the same time, each with its own variables.
void work(int number, int *here) {
  CHECK(wide == 5 && last.number == 0);
  CHECK(reinterpret_cast<alone::size_t>(alone::hidden(&wide)) % 256 == 0);
  wide = number;
  last.number = number;
  count(*here, 1);
  wait_for(*here, 8);
  CHECK(wide == number && last.number == number);
  CHECK(alone::deep(10) == 10); // Windows gives a thread 1 MiB.
}
void eight_threads() {
  int here = 0;
  hs::thread all[8];
  for (int i = 0; i < 8; ++i) {
    all[i] = hs::thread(work, i + 1, &here);
  }
  for (hs::thread &one : all) {
    one.join();
  }
  CHECK(ended == 36);
  CHECK(wide == 5 && last.number == 0);
}

/// A thread begins the next one. On i386 it finds its variables with one of
/// three descriptors, which it has from the thread before it.
void one_after_the_other(int left) {
  CHECK(wide == 5);
  wide = left;
  if (left != 0) {
    hs::thread(one_after_the_other, left - 1).join();
  }
  CHECK(wide == left);
}

void nobody_waits_for_itself() {
  int error = 0;
  hs::thread([&error] {
    error = hs::detail::threads::join(hs::this_thread::get_id().number());
  }).join();
  CHECK(error == static_cast<int>(hs::errc::resource_deadlock_would_occur));
}

/// Four threads want the same lock, and the last word of each comes after the
/// last of its variables.
struct shared {
  hs::mutex door;
  hs::condition_variable changed;
  int sum = 0;
  int left = 4;

  void add(int number) {
    last.number = number;
    for (int i = 0; i < 1000; ++i) {
      const hs::lock_guard guard(door);
      ++sum;
    }
    hs::unique_lock guard(door);
    --left;
    hs::notify_all_at_thread_exit(
        changed, static_cast<hs::unique_lock<hs::mutex> &&>(guard));
  }
};
void locks_and_notices() {
  shared all;
  ended = 0;
  for (int i = 0; i < 4; ++i) {
    hs::thread([&all] { all.add(100); }).detach();
  }
  {
    hs::unique_lock guard(all.door);
    all.changed.wait(guard, [&all] { return all.left == 0; });
    CHECK(all.sum == 4000 && ended == 400);
  }
}

/// A thread that has a lock may take it again. It knows itself by the address
/// of a thread-local variable.
void one_lock_for_four() {
  hs::recursive_mutex door;
  int sum = 0;
  const auto add = [&] {
    for (int i = 0; i < 1000; ++i) {
      const hs::lock_guard first(door);
      const hs::lock_guard second(door);
      ++sum;
    }
  };
  hs::thread all[4];
  for (hs::thread &one : all) {
    one = hs::thread(add);
  }
  for (hs::thread &one : all) {
    one.join();
  }
  CHECK(sum == 4000);
}

void work_until_asked(const hs::stop_token &token, int *stopped) {
  while (!token.stop_requested()) {
    hs::this_thread::yield();
  }
  count(*stopped, 1);
}
void asked_to_stop() {
  int stopped = 0;
  {
    const hs::jthread worker(work_until_asked, &stopped);
  }
  CHECK(stopped == 1);
}

/// Whoever comes first makes the variable, and all others wait for it.
int made = 0;
struct slow {
  slow() : number(7) {
    sys::sleep_for(2000000);
    ++made;
  }
  int number;
};
const slow &the_only_one() {
  static const slow only;
  return only;
}
void a_variable_is_made_once() {
  hs::thread all[4];
  for (hs::thread &one : all) {
    one = hs::thread([] { CHECK(the_only_one().number == 7); });
  }
  for (hs::thread &one : all) {
    one.join();
  }
  CHECK(made == 1);
}

} // namespace

int main() {
  eight_threads();
  hs::thread(one_after_the_other, 6).join();
  nobody_waits_for_itself();
  locks_and_notices();
  one_lock_for_four();
  asked_to_stop();
  a_variable_is_made_once();
  // Its own variables end before those of the whole program.
  ended = 0;
  static const struct look {
    ~look() {
      if (ended != 9) {
        alone::say("a variable of the first thread has not ended\n");
        abort();
      }
    }
  } looks;
  last.number = 9;
  return alone::wrong;
}

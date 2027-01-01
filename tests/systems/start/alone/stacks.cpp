// What threads get from start.hpp on Linux: a stack, and the files of all.
#include "alone.hpp"
#include <headstart/thread.hpp>

namespace hs = headstart;
namespace sys = alone::sys;
namespace start = headstart::detail::start;

namespace {

void count(int &number, int more) {
  __atomic_fetch_add(&number, more, __ATOMIC_RELAXED);
}
void wait_for(const int &number, int wanted) {
  while (__atomic_load_n(&number, __ATOMIC_ACQUIRE) != wanted) {
    hs::this_thread::yield();
  }
}

/// The number that guards a stack begins with 0, and the rest is chance.
void a_stack_has_a_guard() {
  const auto *const bytes =
      reinterpret_cast<const unsigned char *>(&start::stack_guard);
  CHECK(bytes[0] == 0);
  CHECK(start::stack_guard != 0);
}

/// This needs 7.7 of its 8 MiB.
void a_stack_is_large() {
  hs::thread([] { CHECK(alone::deep(115) == 115); }).join();
}
/// Nobody can write into what is below a stack, not even Linux.
void a_stack_has_an_end() {
  hs::thread([] {
    char *const stack_end =
        reinterpret_cast<char *>(start::current) - start::stack_size;
    CHECK(!sys::random_bytes(stack_end, 1).failed());
    CHECK(sys::random_bytes(stack_end - 1, 1).failed());
    CHECK(sys::random_bytes(stack_end - start::gap_size, 1).failed());
  }).join();
}

/// What one thread opens is open for all others.
void files_are_shared() {
  auto file = sys::standard_file(0);
  hs::thread([&file] {
    file = static_cast<sys::file>(
        sys::open_file("/proc/self/maps", sys::to_read, sys::as_it_was).value);
  }).join();
  char letter = 0;
  CHECK(sys::read_some(file, &letter, 1).value == 1);
  sys::close_file(file);
}

/// How many parts the memory of the program has. Linux has a line for each, and
/// so has QEMU.
int parts() {
  const auto file = static_cast<sys::file>(
      sys::open_file("/proc/self/maps", sys::to_read, sys::as_it_was).value);
  int lines = 0;
  char text[512];
  for (long long size = 1; size > 0;) {
    size = sys::read_some(file, text, sizeof(text)).value;
    for (long long i = 0; i < size; ++i) {
      lines += text[i] == '\n' ? 1 : 0;
    }
  }
  sys::close_file(file);
  return lines;
}
/// Whether it has no more parts than so many. QEMU gives a thread of i386 a
/// page of its own, and takes it back only after join(), so this looks again.
bool has_at_most(int most) {
  for (int looks = 0; looks < 1000 && parts() > most; ++looks) {
    hs::this_thread::yield();
  }
  return parts() <= most;
}

/// A page has room for 255 steps, so a thread with 600 needs two more.
int steps_done = 0;
void add_600_steps() {
  for (int i = 0; i < 600; ++i) {
    start::current->variables.add({[](void *) { ++steps_done; }, nullptr});
  }
}
void pages_of_steps_are_given_back() {
  const int before = parts();
  for (int i = 0; i < 20; ++i) {
    hs::thread(add_600_steps).join();
  }
  CHECK(steps_done == 12000 && has_at_most(before));
}
/// Each stack has two parts, with the one below it. Four may be there still.
void stacks_are_given_back() {
  const int before = parts();
  int done = 0;
  for (int i = 1; i <= 100; ++i) {
    hs::thread([&done] { count(done, 1); }).join();
    hs::thread([&done] { count(done, 1); }).detach();
    wait_for(done, 2 * i);
  }
  CHECK(before > 0 && has_at_most(before + 8));
}

/// Tells Linux to have no memory for mprotect() from now on, with the filter of
/// seccomp(2). QEMU doesn't know it. On other processors this asks nothing: for
/// a number like -1, which no call has, Linux for ARM ends the program.
bool refuses_gaps() {
#if defined(__x86_64__)
  constexpr int prctl = 157;
#elif defined(__aarch64__)
  constexpr int prctl = 167;
#else
  constexpr int prctl = 0;
#endif
  struct step {
    unsigned short code;
    unsigned char yes, no; // How many steps to leave out after a question.
    unsigned value;
  };
  static const step steps[] = {
      {0x20, 0, 0, 0}, // Take the number of the call.
      {0x15, 0, 1, static_cast<unsigned>(sys::calls.mprotect)},
      {0x06, 0, 0, 0x5000c}, // Answer with error 12.
      {0x06, 0, 0, 0x7fff0000}};
  const struct {
    unsigned short count;
    const step *first;
  } filter = {4, steps};
  return prctl != 0 && sys::call(prctl, 38, 1, 0, 0, 0) == 0 &&
         sys::call(prctl, 22, 2, &filter) == 0;
}
/// Without what is below its stack, a thread doesn't begin.
void a_stack_needs_its_end() {
  if (!refuses_gaps()) {
    return;
  }
  const int before = parts();
  hs::size_t number = 0;
  const auto nothing = [](void *with) { return with; };
  CHECK(hs::detail::threads::begin(&number, nullptr, nothing, nullptr) == 11);
  CHECK(has_at_most(before));
}

} // namespace

int main() {
  a_stack_has_a_guard();
  a_stack_is_large();
  a_stack_has_an_end();
  files_are_shared();
  pages_of_steps_are_given_back();
  stacks_are_given_back();
  a_stack_needs_its_end(); // The last one, because the filter stays.
  return alone::wrong;
}

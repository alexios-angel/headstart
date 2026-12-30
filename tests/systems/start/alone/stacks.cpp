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

} // namespace

int main() {
  a_stack_is_large();
  a_stack_has_an_end();
  files_are_shared();
  pages_of_steps_are_given_back();
  stacks_are_given_back();
  return alone::wrong;
}

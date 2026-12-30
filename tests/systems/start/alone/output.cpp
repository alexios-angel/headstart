// What the program writes comes out.
#include "alone.hpp"

#include <headstart/cstdio.hpp>

namespace sys = alone::sys;

/// Writes a line to a file that stands in for the standard output, and reads it
/// again.
static void check_line(const char *text) {
  const alone::size_t size = strlen(text);
  sys::remove_name("headstart_output", false);
  // The new file takes the lowest number that is free.
  sys::close_file(1);
  CHECK(sys::open_file("headstart_output", sys::to_change, sys::as_new).value ==
        1);
  CHECK(headstart::puts(text) >= 0);
  static char found[4000];
  CHECK(sys::move_to(1, 0, 0).value == 0);
  CHECK(sys::read_some(1, found, sizeof(found)).value ==
        static_cast<long long>(size) + 1);
  CHECK(memcmp(found, text, size) == 0 && found[size] == '\n');
  sys::remove_name("headstart_output", false);
}

int main() {
  check_line("two words");
  check_line("");
  // Longer than what puts() can write with its new line at once.
  static char text[3000];
  constexpr int sizes[] = {510, 511, 512, 2999};
  for (const int size : sizes) {
    memset(text, 'a', size);
    check_line(text);
  }
  sys::close_file(1);
  CHECK(headstart::puts("nobody can read this") < 0);
  return alone::wrong;
}

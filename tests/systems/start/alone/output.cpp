// What a program writes that has no C library.
#include "alone.hpp"

#include <headstart/cstdio.hpp>
#include <headstart/print.hpp>
#include <headstart/thread.hpp>

namespace sys = alone::sys;
using alone::size_t;
using headstart::detail::c_error;

// This is in <stdio.h>, which has nothing that is missing here. But these
// programs are built without the folder that it is in.
extern "C" {
struct FILE;
extern FILE *stdout;
extern FILE *stderr;
size_t fwrite(const void *from, size_t size, size_t count, FILE *to);
}

/// From here on a file stands in for the standard output, or for the output of
/// errors.
static void begin_output(int number = 1) {
  sys::remove_name("headstart_output", false);
  // The new file takes the lowest number that is free.
  sys::close_file(number);
  CHECK(sys::open_file("headstart_output", sys::to_change, sys::as_new).value ==
        number);
}
/// Reads that file again. It ends with a new line.
static void check_output(const char *text, size_t size, int number = 1) {
  static char found[4000];
  CHECK(sys::move_to(number, 0, 0).value == 0);
  CHECK(sys::read_some(number, found, sizeof(found)).value ==
        static_cast<long long>(size + 1));
  CHECK(memcmp(found, text, size) == 0 && found[size] == '\n');
  sys::remove_name("headstart_output", false);
}

static void check_line(const char *text) {
  begin_output();
  CHECK(headstart::puts(text) >= 0);
  check_output(text, strlen(text));
}
static void check_lines() {
  check_line("two words");
  check_line("");
  // A line with 512 bytes doesn't fit into the array any more.
  static char text[1025];
  for (const size_t size : {510, 511, 512, 1024}) {
    memset(text, 0, sizeof(text));
    memset(text, 'a', size);
    check_line(text);
  }
}

/// Parts of a line. They may have a zero in them.
static void check_parts() {
  begin_output();
  CHECK(fwrite("a\0b", 1, 3, stdout) == 3);
  CHECK(fwrite("", 1, 0, stdout) == 0);
  CHECK(fwrite("nothing", 0, 7, stdout) == 0);
  CHECK(headstart::puts("c") >= 0);
  CHECK(fwrite("112233 not this", 2, 3, stdout) == 3);
  CHECK(headstart::puts("") >= 0);
  check_output("a\0bc\n112233", 11);
}
/// What print() and puts() write comes out in the order of the calls.
static void check_print() {
  begin_output();
  headstart::print("{}{}{}", 'a', '\0', "b");
  CHECK(headstart::puts("c") >= 0);
  headstart::println("{:>6}", 2.5);
  headstart::print("");
  headstart::print(stdout, "{}", 'd');
  CHECK(headstart::puts("") >= 0);
  check_output("a\0bc\n   2.5\nd", 13);
}
/// The same for the output of errors.
static void check_print_of_errors() {
  begin_output(2);
  headstart::println(stderr, "{} is wrong", 'b');
  check_output("b is wrong", 10, 2);
}

#if defined(__linux__) && defined(__x86_64__)
/// No pipe takes so much at once.
constexpr size_t line_size = 100000;
/// Lines with the number of the thread in each place.
static void write_lines(int number) {
  static char lines[3][line_size];
  char *const line = lines[number];
  memset(line, '0' + number, line_size);
  for (int i = 0; i < 3; ++i) {
    line[line_size - 1] = '\0';
    CHECK(headstart::puts(line) >= 0);
    line[line_size - 1] = '\n';
    CHECK(fwrite(line, 1, line_size, stdout) == line_size);
  }
}
/// A pipe that doesn't wait takes a part of a long line, and then says that
/// somebody should try again. Nothing may be lost, and no line may begin
/// before another one has ended.
static void check_a_pipe() {
  sys::close_file(0);
  sys::close_file(1);
  int ends[2] = {};
  CHECK(sys::call(293, ends, 0x800) == 0); // pipe2() with O_NONBLOCK
  CHECK(ends[0] == 0 && ends[1] == 1);
  headstart::thread writers[3];
  for (int i = 0; i < 3; ++i) {
    writers[i] = headstart::thread(write_lines, i);
  }
  static char found[3 * 6 * line_size];
  for (size_t size = 0; size != sizeof(found);) {
    const sys::answer done =
        sys::read_some(0, found + size, sizeof(found) - size);
    size += done.failed() ? 0 : static_cast<size_t>(done.value);
  }
  for (headstart::thread &writer : writers) {
    writer.join();
  }
  int torn = 0;
  for (size_t i = 0; i < sizeof(found); ++i) {
    const size_t place = i % line_size;
    const char wanted = place == line_size - 1 ? '\n' : found[i - place];
    torn += found[i] == wanted ? 0 : 1;
  }
  CHECK(torn == 0);
}
#else
static void check_a_pipe() {}
#endif

/// Nobody can write to a file that is closed. Each thread knows why its own
/// text is lost.
static void check_what_is_lost() {
  constexpr int reason = static_cast<int>(headstart::errc::bad_file_descriptor);
  sys::close_file(1);
  CHECK(headstart::puts("nobody can read this") < 0);
  *c_error() = 0;
  headstart::thread([] {
    CHECK(fwrite("nor this", 1, 8, stdout) == 0);
    CHECK(*c_error() == reason);
  }).join();
  CHECK(*c_error() == 0);
}

int main() {
  check_lines();
  check_parts();
  check_print();
  check_a_pipe();
  // From here on nobody reads what is wrong. The program still ends with it.
  begin_output(2);
  CHECK(fwrite("a is wrong\n", 1, 11, stderr) == 11);
  check_output("a is wrong", 10, 2);
  check_print_of_errors();
  check_what_is_lost();
  return alone::wrong;
}

// Constructors, main() with its arguments, and what is done at the end.
#include "alone.hpp"

/// The end of the program can't give a number any more.
static void check_end(bool good, const char *text) {
  if (!good || alone::wrong != 0) {
    alone::say(text);
    alone::sys::call(alone::sys::calls.exit_group, 1);
  }
}

static int order = 0;
struct counted {
  counted() : number(++order) {}
  ~counted() { check_end(order-- == number, "wrong order of variables\n"); }
  counted(const counted &) = delete;
  counted &operator=(const counted &) = delete;
  int number;
};
static const counted first;
static const counted second;

// What begins first ends last, after all variables.
static int begun = 0;
static int ended = 0;
__attribute__((__constructor__(101))) static void begin_1() { begun = 1; }
__attribute__((__constructor__(102))) static void begin_2() { begun += begun; }
__attribute__((__destructor__(102))) static void end_2() { ended = 5 - order; }
__attribute__((__destructor__(101))) static void end_1() {
  check_end(ended == 5, "wrong order of destructors\n");
}

static thread_local int variable = 42;
static thread_local char zeros[3];

/// Has an array on its stack, which -fstack-protector guards.
__attribute__((__noinline__)) static char last(const char *text) {
  char copy[64] = {};
  memcpy(copy, text, strlen(text));
  return alone::hidden(static_cast<char *>(copy))[strlen(text) - 1];
}

int main(int count, char **arguments, char **variables) {
  CHECK(begun == 2);
  CHECK(first.number == 1 && second.number == 2);
  CHECK(count == 1 && arguments[0][0] != '\0' && arguments[1] == nullptr);
  CHECK(variables == environ && variables == arguments + 2);
  CHECK(alone::hidden(variable) == 42 && zeros[2] == 0);
  CHECK(last("text") == 't');
  // Variables come after what atexit() is given later, the last one first. 600
  // steps need more than one page.
  static int steps = 0;
  atexit([] { check_end(steps == 600 && order == 2, "wrong at the end\n"); });
  for (int i = 0; i < 600; ++i) {
    atexit([] { ++steps; });
  }
  return 0;
}

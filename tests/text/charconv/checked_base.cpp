// With HEADSTART_CHECKS=1 a base that doesn't exist ends the program, because
// it would read outside of a table.
// needs: googlemock
#define HEADSTART_CHECKS 1
#define HEADSTART_ABORT(text) (std::fputs(text, stderr), std::_Exit(1))
#include "check.hpp"

#include <cstdio>
#include <cstdlib>

#include <headstart/charconv.hpp>

static bool writes_in(int base) {
  char text[80];
  return bool(headstart::to_chars(text, text + 80, 35, base));
}
static bool reads_in(int base) {
  const char text[] = "1010";
  int value = 0;
  return bool(headstart::from_chars(text, text + 4, value, base));
}

// Each of these ends a process of its own.
TEST(checked_base, the_first_and_the_last_exist) {
  CHECK(writes_in(2) && writes_in(36));
  CHECK(reads_in(2) && reads_in(36));
}
TEST(checked_base, others_end_the_program) {
  for (const int base : {-1, 0, 1, 37, 100}) {
    EXPECT_DEATH(writes_in(base), "from 2 to 36");
    EXPECT_DEATH(reads_in(base), "from 2 to 36");
  }
}

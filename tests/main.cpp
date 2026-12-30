#include "check.hpp"

#if HEADSTART_GOOGLETEST

int main(int argc, char **argv) {
  testing::InitGoogleMock(&argc, argv);
  return RUN_ALL_TESTS();
}

#else // The little that a test needs where GoogleTest can't go.

#include <cstdio>
#include <cstring>

static check::test *first = nullptr;
static check::test **last = &first;
static int wrong = 0;

check::test::test(const char *as_name, void (*with_body)())
    : name(as_name), body(with_body), next(nullptr) {
  *last = this;
  last = &next;
}

void check::failed(const char *file, int line, const char *text) {
  ++wrong;
  std::printf("%s:%d: %s doesn't hold\n", file, line, text);
}

/// Runs all tests, or those that have the first argument in their names.
int main(int argc, char **argv) {
  int count = 0;
  for (const check::test *one = first; one != nullptr; one = one->next) {
    if (argc > 1 && std::strstr(one->name, argv[1]) == nullptr) {
      continue;
    }
    ++count;
    std::printf("%s\n", one->name);
    std::fflush(stdout);
    one->body();
  }
  std::printf("%d tests, %d mistakes\n", count, wrong);
  return wrong == 0 ? 0 : 1;
}

#endif

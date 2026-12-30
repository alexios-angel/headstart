#include "check.hpp"

#include <headstart/cstdio.hpp>

#include <cstdio>
#include <string>
#include <type_traits>

#if __has_include(<unistd.h>)
#include <unistd.h>
#define CAN_READ_THE_OUTPUT 1
#endif

namespace hs = headstart;

TEST(cstdio, puts_has_the_type_of_c) {
  CHECK(std::is_same_v<decltype(&hs::puts), int (*)(const char *)>);
}

#ifdef CAN_READ_THE_OUTPUT
/// What a function writes to the standard output.
template <class F> static std::string output_of(F act) {
  std::fflush(stdout);
  const int before = dup(STDOUT_FILENO);
  std::FILE *const file = std::tmpfile();
  CHECK(file != nullptr);
  dup2(fileno(file), STDOUT_FILENO);
  act();
  std::fflush(stdout);
  dup2(before, STDOUT_FILENO);
  close(before);
  std::fseek(file, 0, SEEK_END);
  std::string text(static_cast<std::size_t>(std::ftell(file)), '\0');
  std::rewind(file);
  CHECK_EQ(std::fread(text.data(), 1, text.size(), file), text.size());
  std::fclose(file);
  return text;
}

TEST(cstdio, puts_writes_a_line) {
  int answer = -1;
  CHECK_EQ(output_of([&] { answer = hs::puts("two words"); }), "two words\n");
  CHECK(answer >= 0);
  CHECK_EQ(output_of([] { hs::puts(""); }), "\n");
}

TEST(cstdio, puts_keeps_the_order_with_the_c_library) {
  const std::string text = output_of([] {
    std::printf("1 ");
    hs::puts("2");
    std::printf("3 ");
    std::puts("4");
    hs::puts("5");
  });
  CHECK_EQ(text, "1 2\n3 4\n5\n");
}

// clang calls both functions in such a line if a constant could.
TEST(cstdio, puts_is_only_called_for_the_text_that_is_chosen) {
  for (const bool good : {true, false}) {
    const std::string text =
        output_of([&] { good ? hs::puts("yes") : hs::puts("no"); });
    CHECK_EQ(text, good ? "yes\n" : "no\n");
  }
}
#endif

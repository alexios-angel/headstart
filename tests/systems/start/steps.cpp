// What a program does at its end.
#include "check.hpp"

#include <headstart/config.hpp>

#if !HEADSTART_MSVC
#include <headstart/detail/start_steps.hpp>

#ifdef HEADSTART_KNOWS_SYSTEM
#include <memory>

namespace start = headstart::detail::start;

namespace {

start::ending *now = nullptr;
int next = 0;
int wrong = 0;

/// Has to be the one with this number.
template <class T> void expect(void *number) {
  wrong += *static_cast<T *>(number) == --next ? 0 : 1;
}

} // namespace

TEST(start, the_last_step_is_done_first) {
  int numbers[1000]; // more than fit into one page
  const auto steps = std::make_unique<start::ending>();
  next = 0;
  wrong = 0;
  for (int &number : numbers) {
    number = next++;
    CHECK(steps->add({expect<int>, &number}));
  }
  steps->run();
  CHECK_EQ(next, 0);
  CHECK_EQ(wrong, 0);
}

TEST(start, a_step_may_add_another_one) {
  const auto steps = std::make_unique<start::ending>();
  now = steps.get();
  next = 1;
  wrong = 0;
  int zero = 0;
  steps->add({[](void *number) { now->add({expect<int>, number}); }, &zero});
  steps->run();
  CHECK_EQ(next, 0);
  CHECK_EQ(wrong, 0);
}

TEST(start, constructors_get_what_main_gets) {
  static int order = 0;
  using text = const char *const *;
  const start::constructor steps[] = {
      [](int count, text arguments, text) {
        order = order * 100 + count * 10 + (arguments[0][0] - '0');
      },
      [](int, text, text variables) {
        order = order * 100 + (variables == nullptr ? 1 : 2);
      },
  };
  const char *const arguments[] = {"3", "4", nullptr};
  start::run_constructors(steps, steps + 2, 2, arguments, arguments);
  CHECK_EQ(order, 2302);
}

TEST(start, destructors_come_last_to_first) {
  static int order = 0;
  using text = const char *const *;
  const start::constructor steps[] = {
      [](int, text, text) { order = order * 10 + 1; },
      [](int, text, text) { order = order * 10 + 2; },
      [](int, text, text) { order = order * 10 + 3; },
  };
  start::run_destructors(steps, steps + 3);
  CHECK_EQ(order, 321);
}
#endif
#endif

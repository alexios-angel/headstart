#include "check.hpp"

#include <headstart/detail/unforeseen.hpp>

namespace detail = headstart::detail;

CONSTEXPR_TEST(unforeseen, chooses) {
  const int numbers[] = {1, 2};
  int other = 3;
  const int *const none = nullptr;
  for (int i = 0; i < 4; ++i) {
    const bool holds = i % 2 == 0;
    CHECK(detail::unforeseen(holds, numbers, numbers + 1) ==
          (holds ? numbers : numbers + 1));
    CHECK(detail::unforeseen(holds, none, numbers) ==
          (holds ? nullptr : numbers));
    *detail::unforeseen(holds, &other, &other) += 1;
    CHECK_EQ(detail::unforeseen(holds, headstart::size_t{7}), holds ? 7U : 0U);
  }
  CHECK_EQ(other, 7);
}
// What hides a value from the compiler doesn't change it.
CONSTEXPR_20_TEST(unforeseen, keeps_values) {
  const int number = 5;
  CHECK(detail::load_now(&number) == &number);
  CHECK_EQ(detail::hidden(number), 5);
  CHECK(detail::hidden(&number) == &number);
}

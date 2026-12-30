// A list in braces is the one of std.
#include "check.hpp"

#include <headstart/initializer_list.hpp>

constexpr int sum(headstart::initializer_list<int> numbers) {
  int result = 0;
  for (const int number : numbers) {
    result += number;
  }
  return result;
}

CONSTEXPR_TEST(initializer_list, loop) { CHECK_EQ(sum({1, 2, 3}), 6); }

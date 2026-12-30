// The same random operations as with std's stack.
#include "check.hpp"
#include "same.hpp"

#include <headstart/list.hpp>
#include <headstart/stack.hpp>

#include <stack>

namespace hs = headstart;

namespace {
template <class T, class Container> same::u64 plays() {
  return same::rows<same::stack_driver, hs::stack<T, Container>, std::stack<T>>(
      3000);
}
} // namespace

// They only run, because std::stack isn't constexpr in every version.
TEST(stack, does_the_same_as_std) {
  CHECK_EQ((plays<int, hs::deque<int>>()), 3000U);
  CHECK_EQ((plays<int, hs::list<int>>()), 3000U);
  CHECK_EQ((plays<same::heavy, hs::deque<same::heavy>>()), 3000U);
}
#if HEADSTART_STANDARD >= 202002L
TEST(stack, does_the_same_while_compiling) {
  CHECK_EQ(
      (same::compiled_rows<same::stack_driver, hs::stack<int>, std::stack<int>>(
          std::make_index_sequence<20>{})),
      100);
}
#endif

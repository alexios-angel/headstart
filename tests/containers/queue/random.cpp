// The same random operations as with std's queue.
#include "check.hpp"
#include "same.hpp"

#include <headstart/list.hpp>
#include <headstart/queue.hpp>

#include <queue>

namespace hs = headstart;

namespace {
template <class T, class Container> same::u64 plays() {
  return same::rows<same::queue_driver, hs::queue<T, Container>, std::queue<T>>(
      3000);
}
} // namespace

// They only run, because std::queue isn't constexpr in every version.
TEST(queue, does_the_same_as_std) {
  CHECK_EQ((plays<int, hs::deque<int>>()), 3000U);
  CHECK_EQ((plays<int, hs::list<int>>()), 3000U);
  CHECK_EQ((plays<same::heavy, hs::deque<same::heavy>>()), 3000U);
}
#if HEADSTART_STANDARD >= 202002L
TEST(queue, does_the_same_while_compiling) {
  CHECK_EQ(
      (same::compiled_rows<same::queue_driver, hs::queue<int>, std::queue<int>>(
          std::make_index_sequence<20>{})),
      100);
}
#endif

// The same random operations as with std's deque.
#include "../pages.hpp"
#include "same.hpp"

#include <deque>

namespace hs = headstart;

namespace {
template <class T> same::u64 plays() {
  return same::rows<same::deque_driver, hs::deque<T>, std::deque<T>>(20000);
}
/// It has memory of its own, so a sanitizer sees one that is forgotten or ended
/// twice, and a page has only eight.
struct alignas(128) large_owner : same::heavy {
  using same::heavy::heavy;
  PADDED
};
} // namespace

// They only run, because std::deque isn't constexpr in every version.
TEST(deque, does_the_same_as_std) {
  CHECK_EQ(plays<int>(), 20000U);
  CHECK_EQ(plays<large>(), 20000U);
}
TEST(deque, does_the_same_with_owners) {
  CHECK_EQ(plays<same::heavy>(), 20000U);
  CHECK_EQ(plays<large_owner>(), 20000U);
}
#if HEADSTART_STANDARD >= 202002L
TEST(deque, does_the_same_while_compiling) {
  CHECK_EQ(
      (same::compiled_rows<same::deque_driver, hs::deque<large>,
                           std::deque<large>>(std::make_index_sequence<20>{})),
      100);
}
#endif

// The same random operations as with std's list.
#include "check.hpp"
#include "same.hpp"

#include <headstart/list.hpp>

#include <list>

namespace hs = headstart;

// They only run, because std::list isn't constexpr in every version.
TEST(list, does_the_same_as_std) {
  CHECK_EQ(
      (same::rows<same::list_driver, hs::list<int>, std::list<int>>(20000)),
      20000U);
}
// Each element has memory of its own, so a sanitizer sees one that is forgotten
// or ended twice.
TEST(list, does_the_same_with_owners) {
  CHECK_EQ((same::rows<same::list_driver, hs::list<same::heavy>,
                       std::list<same::heavy>>(20000)),
           20000U);
}
#if HEADSTART_STANDARD >= 202002L
TEST(list, does_the_same_while_compiling) {
  CHECK_EQ(
      (same::compiled_rows<same::list_driver, hs::list<int>, std::list<int>>(
          std::make_index_sequence<20>{})),
      100);
}
#endif

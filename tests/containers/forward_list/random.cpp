// The same random operations as with the one of std.
#include "check.hpp"
#include "same.hpp"

#include <headstart/forward_list.hpp>

#include <forward_list>

namespace hs = headstart;

// They only run, because std::forward_list isn't constexpr in every version.
TEST(forward_list, does_the_same_as_std) {
  CHECK_EQ((same::rows<same::forward_list_driver, hs::forward_list<int>,
                       std::forward_list<int>>(20000)),
           20000U);
}
// Each element has memory of its own, so a sanitizer sees one that is forgotten
// or ended twice.
TEST(forward_list, does_the_same_with_owners) {
  CHECK_EQ((same::rows<same::forward_list_driver, hs::forward_list<same::heavy>,
                       std::forward_list<same::heavy>>(20000)),
           20000U);
}
#if HEADSTART_STANDARD >= 202002L
TEST(forward_list, does_the_same_while_compiling) {
  CHECK_EQ((same::compiled_rows<same::forward_list_driver,
                                hs::forward_list<int>, std::forward_list<int>>(
               std::make_index_sequence<20>{})),
           100);
}
#endif

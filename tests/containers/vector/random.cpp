// The same random operations as with std's vector.
#include "check.hpp"
#include "same.hpp"

#include <headstart/vector.hpp>

#include <vector>

namespace hs = headstart;

// They only run, because std::vector isn't constexpr in every version.
TEST(vector, does_the_same_as_std) {
  CHECK_EQ((same::rows<same::vector_driver, hs::vector<int>, std::vector<int>>(
               20000)),
           20000U);
}
// Each element has memory of its own, so a sanitizer sees one that is forgotten
// or ended twice.
TEST(vector, does_the_same_with_owners) {
  CHECK_EQ((same::rows<same::vector_driver, hs::vector<same::heavy>,
                       std::vector<same::heavy>>(20000)),
           20000U);
}
#if HEADSTART_STANDARD >= 202002L
TEST(vector, does_the_same_while_compiling) {
  CHECK_EQ(
      (same::compiled_rows<same::vector_driver, hs::vector<int>,
                           std::vector<int>>(std::make_index_sequence<20>{})),
      100);
}
#endif

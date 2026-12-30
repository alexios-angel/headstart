// The same random operations as with std's map.
#include "check.hpp"
#include "same.hpp"

#include <headstart/map.hpp>

#include <map>

namespace hs = headstart;

// In C++23, clang 17 can't read operator[] of the map of libstdc++ 14.
#if !(defined(__clang__) && __clang_major__ == 17 && defined(__GLIBCXX__) &&   \
      HEADSTART_STANDARD > 202002L)
// They only run, because std::map isn't constexpr in every version.
TEST(map, does_the_same_as_std) {
  CHECK_EQ((same::rows<same::associative_driver<same::map_kind>,
                       hs::map<int, int>, std::map<int, int>>(20000)),
           20000U);
  CHECK_EQ((same::rows<same::associative_driver<same::multimap_kind>,
                       hs::multimap<int, int>, std::multimap<int, int>>(20000)),
           20000U);
}
// Each element has memory of its own, so a sanitizer sees one that is forgotten
// or ended twice.
TEST(map, does_the_same_with_owners) {
  using ours = hs::map<same::heavy, same::heavy>;
  using theirs = std::map<same::heavy, same::heavy>;
  CHECK_EQ((same::rows<same::associative_driver<same::map_kind>, ours, theirs>(
               20000)),
           20000U);
  using our_many = hs::multimap<same::heavy, same::heavy>;
  using their_many = std::multimap<same::heavy, same::heavy>;
  CHECK_EQ((same::rows<same::associative_driver<same::multimap_kind>, our_many,
                       their_many>(20000)),
           20000U);
}
#if HEADSTART_STANDARD >= 202002L
TEST(map, does_the_same_while_compiling) {
  CHECK_EQ((same::compiled_rows<same::associative_driver<same::map_kind>,
                                hs::map<int, int>, std::map<int, int>>(
               std::make_index_sequence<20>{})),
           100);
  CHECK_EQ(
      (same::compiled_rows<same::associative_driver<same::multimap_kind>,
                           hs::multimap<int, int>, std::multimap<int, int>>(
          std::make_index_sequence<20>{})),
      100);
}
#endif

#endif

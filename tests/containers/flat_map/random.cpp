// The same random operations as with std's map. A flat one has to give the same
// answers, and std has one only since C++23.
#include "check.hpp"
#include "same.hpp"

#include <headstart/flat_map.hpp>

#include <map>

namespace hs = headstart;

#if HEADSTART_STD_MAKES_TUPLES
// They only run, because std::map isn't constexpr in every version.
TEST(flat_map, does_the_same_as_std) {
  CHECK_EQ((same::rows<same::associative_driver<same::map_kind>,
                       hs::flat_map<int, int>, std::map<int, int>>(20000)),
           20000U);
  CHECK_EQ(
      (same::rows<same::associative_driver<same::multimap_kind>,
                  hs::flat_multimap<int, int>, std::multimap<int, int>>(20000)),
      20000U);
}
// Each element has memory of its own, so a sanitizer sees one that is forgotten
// or ended twice.
TEST(flat_map, does_the_same_with_owners) {
  using ours = hs::flat_map<same::heavy, same::heavy>;
  using theirs = std::map<same::heavy, same::heavy>;
  CHECK_EQ((same::rows<same::associative_driver<same::map_kind>, ours, theirs>(
               20000)),
           20000U);
  using our_many = hs::flat_multimap<same::heavy, same::heavy>;
  using their_many = std::multimap<same::heavy, same::heavy>;
  CHECK_EQ((same::rows<same::associative_driver<same::multimap_kind>, our_many,
                       their_many>(20000)),
           20000U);
}
#if HEADSTART_STANDARD >= 202002L
TEST(flat_map, does_the_same_while_compiling) {
  CHECK_EQ((same::compiled_rows<same::associative_driver<same::map_kind>,
                                hs::flat_map<int, int>, std::map<int, int>>(
               std::make_index_sequence<20>{})),
           100);
  CHECK_EQ((same::compiled_rows<same::associative_driver<same::multimap_kind>,
                                hs::flat_multimap<int, int>,
                                std::multimap<int, int>>(
               std::make_index_sequence<20>{})),
           100);
}
#endif

#endif

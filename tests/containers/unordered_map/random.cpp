// The same random operations as with std's unordered_map.
#include "../tables.hpp"
#include "same.hpp"

#include <unordered_map>

namespace hs = headstart;

// In C++23, clang 16 can't read how std's map takes a list: it doesn't find out
// that a list is no std::pair.
#if HEADSTART_STD_MAKES_TUPLES &&                                              \
    !(defined(__clang__) && __clang_major__ == 16 && __cplusplus > 202002L)
// They only run, because std::unordered_map isn't constexpr in every version.
TEST(unordered_map, does_the_same_as_std) {
  CHECK_EQ(
      (same::rows<same::associative_driver<same::unordered_map_kind>,
                  hs::unordered_map<int, int>, std::unordered_map<int, int>>(
          20000)),
      20000U);
  CHECK_EQ((same::rows<same::associative_driver<same::unordered_multimap_kind>,
                       hs::unordered_multimap<int, int>,
                       std::unordered_multimap<int, int>>(20000)),
           20000U);
}
TEST(unordered_map, does_the_same_with_one_number_for_all_keys) {
  using hash = bad_hash<1>;
  CHECK_EQ((same::rows<same::associative_driver<same::unordered_map_kind>,
                       hs::unordered_map<int, int, hash>,
                       std::unordered_map<int, int, hash>>(5000)),
           5000U);
  CHECK_EQ((same::rows<same::associative_driver<same::unordered_multimap_kind>,
                       hs::unordered_multimap<int, int, hash>,
                       std::unordered_multimap<int, int, hash>>(5000)),
           5000U);
}
// Each element has memory of its own, so a sanitizer sees one that is forgotten
// or ended twice.
TEST(unordered_map, does_the_same_with_owners) {
  using ours = hs::unordered_map<same::heavy, same::heavy, same::hash_of>;
  using theirs = std::unordered_map<same::heavy, same::heavy, same::hash_of>;
  CHECK_EQ((same::rows<same::associative_driver<same::unordered_map_kind>, ours,
                       theirs>(20000)),
           20000U);
  using our_many =
      hs::unordered_multimap<same::heavy, same::heavy, same::hash_of>;
  using their_many =
      std::unordered_multimap<same::heavy, same::heavy, same::hash_of>;
  CHECK_EQ((same::rows<same::associative_driver<same::unordered_multimap_kind>,
                       our_many, their_many>(20000)),
           20000U);
}
#endif

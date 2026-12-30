// The same random operations as with std's unordered_set.
#include "check.hpp"
#include "same.hpp"

#include <headstart/unordered_set.hpp>

#include <unordered_set>

namespace hs = headstart;

// They only run, because std::unordered_set isn't constexpr in every version.
TEST(unordered_set, does_the_same_as_std) {
  CHECK_EQ((same::rows<same::associative_driver<same::unordered_set_kind>,
                       hs::unordered_set<int>, std::unordered_set<int>>(20000)),
           20000U);
  CHECK_EQ(
      (same::rows<same::associative_driver<same::unordered_multiset_kind>,
                  hs::unordered_multiset<int>, std::unordered_multiset<int>>(
          20000)),
      20000U);
}
// Each element has memory of its own, so a sanitizer sees one that is forgotten
// or ended twice.
TEST(unordered_set, does_the_same_with_owners) {
  using ours = hs::unordered_set<same::heavy, same::hash_of>;
  using theirs = std::unordered_set<same::heavy, same::hash_of>;
  CHECK_EQ((same::rows<same::associative_driver<same::unordered_set_kind>, ours,
                       theirs>(20000)),
           20000U);
  using our_many = hs::unordered_multiset<same::heavy, same::hash_of>;
  using their_many = std::unordered_multiset<same::heavy, same::hash_of>;
  CHECK_EQ((same::rows<same::associative_driver<same::unordered_multiset_kind>,
                       our_many, their_many>(20000)),
           20000U);
}

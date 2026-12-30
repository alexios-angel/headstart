// The same random operations as with std's set.
#include "check.hpp"
#include "same.hpp"

#include <headstart/set.hpp>

#include <set>

namespace hs = headstart;

// They only run, because std::set isn't constexpr in every version.
TEST(set, does_the_same_as_std) {
  CHECK_EQ((same::rows<same::associative_driver<same::set_kind>, hs::set<int>,
                       std::set<int>>(20000)),
           20000U);
  CHECK_EQ((same::rows<same::associative_driver<same::multiset_kind>,
                       hs::multiset<int>, std::multiset<int>>(20000)),
           20000U);
}
// Each element has memory of its own, so a sanitizer sees one that is forgotten
// or ended twice.
TEST(set, does_the_same_with_owners) {
  using ours = hs::set<same::heavy>;
  using theirs = std::set<same::heavy>;
  CHECK_EQ((same::rows<same::associative_driver<same::set_kind>, ours, theirs>(
               20000)),
           20000U);
  using our_many = hs::multiset<same::heavy>;
  using their_many = std::multiset<same::heavy>;
  CHECK_EQ((same::rows<same::associative_driver<same::multiset_kind>, our_many,
                       their_many>(20000)),
           20000U);
}
#if HEADSTART_STANDARD >= 202002L
TEST(set, does_the_same_while_compiling) {
  CHECK_EQ((same::compiled_rows<same::associative_driver<same::set_kind>,
                                hs::set<int>, std::set<int>>(
               std::make_index_sequence<20>{})),
           100);
  CHECK_EQ((same::compiled_rows<same::associative_driver<same::multiset_kind>,
                                hs::multiset<int>, std::multiset<int>>(
               std::make_index_sequence<20>{})),
           100);
}
#endif

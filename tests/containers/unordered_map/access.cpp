// The functions that find a value by its key, and make it if there is none.
#include "../tables.hpp"

#include <headstart/string.hpp>

namespace hs = headstart;

CONSTEXPR_20_TEST(unordered_map, index_makes_what_is_missing) {
  hs::unordered_map<int, int> all;
  index_makes_what_is_missing(all);
}
CONSTEXPR_20_TEST(unordered_map, at_finds_what_is_there) {
  hs::unordered_map<int, int> all;
  at_finds_what_is_there(all);
}
#if HEADSTART_EXCEPTIONS
TEST(unordered_map, at_throws_if_nothing_is_there) {
  at_throws_if_nothing_is_there<hs::unordered_map<int, int>>();
}
#endif
CONSTEXPR_20_TEST(unordered_map, try_emplace_keeps_what_it_does_not_need) {
  hs::unordered_map<ticket, ticket> all;
  try_emplace_keeps_what_it_does_not_need(all);
}
CONSTEXPR_20_TEST(unordered_map, insert_or_assign_does_one_of_both) {
  hs::unordered_map<int, int> all;
  insert_or_assign_does_one_of_both(all);
}
CONSTEXPR_20_TEST(unordered_map, makes_a_key_only_when_it_has_to) {
  hs::unordered_map<label, int, hash_of_number, same_number> all;
  makes_a_key_only_when_it_has_to(all);
}
CONSTEXPR_20_TEST(unordered_map, counts_words) {
  hs::unordered_map<hs::string, int> counts;
  for (const char *const word :
       {"one", "two", "a word that needs memory of its own", "two", "",
        "a word that needs memory of its own", "two"}) {
    ++counts[word];
  }
  CHECK_EQ(counts.size(), 4U);
  CHECK_EQ(counts.at("two"), 3);
  CHECK_EQ(counts.at("a word that needs memory of its own"), 2);
  CHECK_EQ(counts.at(""), 1);
  CHECK(!counts.contains("three"));
  CHECK_EQ(counts.erase("two"), 1U);
  const hs::unordered_map<hs::string, int> copy = counts;
  CHECK(copy == counts);
}

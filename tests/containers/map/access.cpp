// The functions that find a value by its key, and make it if there is none.
#include "../trees.hpp"

namespace hs = headstart;

CONSTEXPR_20_TEST(map, index_makes_what_is_missing) {
  hs::map<int, int> all;
  index_makes_what_is_missing(all);
}
CONSTEXPR_20_TEST(map, at_finds_what_is_there) {
  hs::map<int, int> all;
  at_finds_what_is_there(all);
}
#if HEADSTART_EXCEPTIONS
TEST(map, at_throws_if_nothing_is_there) {
  at_throws_if_nothing_is_there<hs::map<int, int>>();
}
#endif
CONSTEXPR_20_TEST(map, try_emplace_keeps_what_it_does_not_need) {
  hs::map<ticket, ticket> all;
  try_emplace_keeps_what_it_does_not_need(all);
}
CONSTEXPR_20_TEST(map, insert_or_assign_does_one_of_both) {
  hs::map<int, int> all;
  insert_or_assign_does_one_of_both(all);
}
CONSTEXPR_20_TEST(map, makes_a_key_only_when_it_has_to) {
  hs::map<label, int, smaller_number> all;
  makes_a_key_only_when_it_has_to(all);
}

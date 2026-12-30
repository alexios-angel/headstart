// What is left when an element can't be copied, or two can't be compared.
#include "../trees.hpp"

namespace hs = headstart;

#if HEADSTART_EXCEPTIONS
// They only run, because an exception in a constant is an error.
TEST(map, is_as_before_when_something_fails) {
  is_as_before_when_something_fails<hs::set<fragile>>();
  is_as_before_when_something_fails<hs::multiset<fragile>>();
}
TEST(map, stays_usable_when_something_fails) {
  stays_usable_when_something_fails<hs::multiset<fragile>>();
}
TEST(map, merges_without_a_loss) { merges_without_a_loss<hs::set<fragile>>(); }
TEST(map, keeps_a_node_when_a_comparison_fails) {
  keeps_a_node_when_a_comparison_fails<hs::set<fragile>>();
}
TEST(map, that_cant_be_made_leaves_nothing) {
  that_cant_be_made_leaves_nothing<hs::set<fragile>>();
}
#endif

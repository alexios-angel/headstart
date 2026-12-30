// Nodes that leave a table and go into another one.
#include "../tables.hpp"

namespace hs = headstart;

CONSTEXPR_20_TEST(unordered_map, takes_nodes_out_and_in) {
  with_each_table([](auto &all) { takes_nodes_out_and_in(all); });
}
CONSTEXPR_20_TEST(unordered_map, says_what_became_of_a_node) {
  hs::unordered_map<int, int> all;
  says_what_became_of_a_node(all);
  puts_a_node_near_a_hint(all);
}
TEST(unordered_map, gives_an_element_another_key) {
  gives_an_element_another_key<hs::unordered_map<int, int>>();
}
CONSTEXPR_20_TEST(unordered_map, holds_a_node) {
  hs::unordered_set<int> all;
  holds_a_node(all);
}
static_assert(
    hs::is_same_v<hs::unordered_map<int, char>::node_type,
                  hs::unordered_multimap<int, char, opposite_hash>::node_type>);
static_assert(
    hs::is_same_v<hs::unordered_set<int>::node_type,
                  hs::unordered_multiset<int, opposite_hash>::node_type>);

CONSTEXPR_20_TEST(unordered_map, takes_the_elements_of_another_table) {
  takes_the_elements_of_another<hs::unordered_set<int>,
                                hs::unordered_set<int, opposite_hash>,
                                hs::unordered_multiset<int>>();
  hs::unordered_map<int, int> from{{1, 1}, {2, 2}};
  hs::unordered_multimap<int, int, bad_hash<1>> to{{2, 3}};
  to.merge(from);
  CHECK_EQ(digits(to), 122);
  CHECK(from.empty());
  hs::unordered_map<int, int> once{{1, 4}};
  once.merge(to);
  CHECK_EQ(digits(once), 12);
  CHECK_EQ(digits(to), 12);
  CHECK_EQ(once.at(1), 4);
}

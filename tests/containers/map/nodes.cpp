// Nodes that leave a tree and go into another one.
#include "../trees.hpp"

namespace hs = headstart;

CONSTEXPR_20_TEST(map, takes_nodes_out_and_in) {
  with_each_tree([](auto &all) { takes_nodes_out_and_in(all); });
}
CONSTEXPR_20_TEST(map, says_what_became_of_a_node) {
  hs::map<int, int> all;
  says_what_became_of_a_node(all);
  puts_a_node_near_a_hint(all);
}
CONSTEXPR_20_TEST(map, puts_a_node_near_the_hint) {
  hs::multimap<int, int> all{{2, 1}, {2, 2}, {2, 3}};
  auto node = all.extract(all.begin());
  const auto place = all.insert(++all.begin(), hs::move(node));
  CHECK_EQ(place->second, 1);
  CHECK(place == ++all.begin());
  node = all.extract(2);
  CHECK_EQ(node.mapped(), 2);
  CHECK_EQ(all.insert(hs::move(node))->second, 2);
  CHECK_EQ((--all.end())->second, 2);
}
TEST(map, gives_an_element_another_key) {
  gives_an_element_another_key<hs::map<int, int>>();
}
CONSTEXPR_20_TEST(map, holds_a_node) {
  hs::set<int> all;
  holds_a_node(all);
}
static_assert(hs::is_same_v<hs::map<int, char>::node_type,
                            hs::multimap<int, char, hs::greater<>>::node_type>);
static_assert(hs::is_same_v<hs::set<int>::node_type,
                            hs::multiset<int, hs::greater<int>>::node_type>);
static_assert(!hs::is_copy_constructible_v<hs::set<int>::node_type>);

CONSTEXPR_20_TEST(map, takes_the_elements_of_another_tree) {
  takes_the_elements_of_another<hs::set<int>, hs::set<int, hs::greater<>>,
                                hs::multiset<int>>();
  hs::map<int, int> from{{1, 1}, {2, 2}};
  hs::multimap<int, int> to{{2, 3}};
  to.merge(from);
  CHECK_EQ(digits(to), 122);
  CHECK_EQ((--to.end())->second, 2);
}

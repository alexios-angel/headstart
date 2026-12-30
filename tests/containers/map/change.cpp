// What adds elements to a tree, and what takes them away.
#include "../trees.hpp"

namespace hs = headstart;

CONSTEXPR_20_TEST(map, adds_elements) {
  with_each_tree([](auto &all) { adds_elements(all); });
}
CONSTEXPR_20_TEST(map, adds_what_becomes_an_element) {
  hs::map<long, long> all;
  adds_what_becomes_an_element(all);
}

CONSTEXPR_20_TEST(map, takes_a_hint) {
  with_each_tree([](const auto &none) {
    using tree = hs::remove_cvref_t<decltype(none)>;
    takes_each_hint<tree>({});
    takes_each_hint<tree>({4});
    takes_each_hint<tree>({1, 3, 5, 6});
  });
}
CONSTEXPR_20_TEST(map, takes_a_hint_among_equal_keys) {
  with_each_tree([](const auto &none) {
    takes_each_hint<hs::remove_cvref_t<decltype(none)>>({2, 2, 4, 4, 4});
  });
}
CONSTEXPR_20_TEST(map, puts_an_equal_key_near_the_hint) {
  puts_an_equal_key_near_the_hint<hs::multimap<int, int>>();
}

CONSTEXPR_20_TEST(map, takes_elements_away) {
  with_each_tree([](auto &all) {
    takes_elements_away(all);
    takes_a_row_away(all);
  });
}
CONSTEXPR_20_TEST(map, takes_away_what_passes_a_test) {
  with_each_tree([](auto &all) { takes_away_what_passes_a_test(all); });
}
CONSTEXPR_20_TEST(map, tells_a_key_from_a_place) {
  hs::multiset<int, smaller_number> all;
  tells_a_key_from_a_place(all);
  takes_out_what_is_a_key_or_a_place(all);
}
CONSTEXPR_20_TEST(map, takes_a_key_of_its_own) {
  with_each_tree([](auto &all) { takes_a_key_of_its_own(all); });
}
CONSTEXPR_20_TEST(map, never_moves_an_element) {
  with_each_tree([](auto &all) { never_moves_an_element(all); });
}

// Trees that a function returns or takes.
#include "../addresses.hpp"
#include "../trees.hpp"

namespace hs = headstart;

CONSTEXPR_20_TEST(map, keeps_its_nodes_at_another_address) {
  with_each_tree([](const auto &none) {
    using tree = hs::remove_cvref_t<decltype(none)>;
    const auto one = element<tree>(1);
    const auto two = element<tree>(2);
    const auto three = element<tree>(3);
    keeps_its_nodes<tree>({}, two);
    keeps_its_nodes<tree>({one}, two);
    keeps_its_nodes<tree>({one, two, three}, two);
    does_first<tree>(
        {one, two, three}, [&](tree &all) { all.insert(two); },
        [](tree &all) { CHECK(all.find(4) == all.end()); },
        [](tree &all) { CHECK(all.contains(3)); },
        [](tree &all) { CHECK_EQ(all.count(3), 1U); },
        [](tree &all) { CHECK(all.lower_bound(4) == all.end()); },
        [](tree &all) { CHECK(all.upper_bound(3) == all.end()); },
        [](tree &all) { CHECK_EQ(all.erase(3), 1U); },
        [](tree &all) { CHECK(!all.extract(3).empty()); },
        [&](tree &all) { all.merge(returned<tree>({three, one})); });
  });
}
// A container without elements leads to itself only.
CONSTEXPR_20_TEST(map, copies_nothing) {
  with_each_tree([](const auto &none) {
    auto all = none;
    CHECK(all.begin() == all.end());
    CHECK(all.end() != none.end());
    all.insert(element<decltype(all)>(1));
    CHECK_EQ(digits(all), 1);
    CHECK_EQ(digits(none), 0);
  });
}
// A tree that is a part of another object, here of an element of a tree.
CONSTEXPR_20_TEST(map, is_the_value_of_another_map) {
  hs::map<int, hs::map<int, int>> all{{1, {{2, 3}}}};
  all.insert(*all.begin());
  all.insert({2, all.at(1)});
  CHECK_EQ(all.at(2).at(2), 3);
  hs::map<int, hs::map<int, int>> copy = all;
  CHECK(copy == all);
#if HEADSTART_GCC == 11
  // It doesn't find the way from a base of such an object back to the object.
  if (headstart::is_constant_evaluated()) {
    return;
  }
#endif
  copy[2] = {{4, 5}};
  copy[3] = copy[2];
  copy[1] = static_cast<hs::map<int, int> &&>(copy[2]);
  CHECK_EQ(copy.at(1).at(4) + copy.at(3).at(4), 10);
  CHECK(copy.at(2).empty());
}

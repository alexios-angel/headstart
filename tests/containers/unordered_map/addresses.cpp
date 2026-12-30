// Tables that a function returns or takes.
#include "../addresses.hpp"
#include "../tables.hpp"

namespace hs = headstart;

CONSTEXPR_20_TEST(unordered_map, keeps_its_nodes_at_another_address) {
  with_each_table([](const auto &none) {
    using table = hs::remove_cvref_t<decltype(none)>;
    const auto one = element<table>(1);
    const auto two = element<table>(2);
    const auto three = element<table>(3);
    keeps_its_nodes<table>({}, two);
    keeps_its_nodes<table>({one, two, three}, two);
    does_first<table>(
        {one, two, three}, [&](table &all) { all.insert(two); },
        [](table &all) { CHECK(all.find(4) == all.end()); },
        [](table &all) { CHECK(all.contains(3)); },
        [](table &all) { CHECK_EQ(all.erase(3), 1U); },
        [](table &all) { CHECK(!all.extract(3).empty()); },
        [](table &all) { all.rehash(20); },
        [&](table &all) { all.merge(returned<table>({three, one})); });
  });
}
CONSTEXPR_20_TEST(unordered_map, is_the_value_of_another_map) {
  is_the_value_of_another_map<
      hs::unordered_map<int, hs::unordered_map<int, int>>>();
}

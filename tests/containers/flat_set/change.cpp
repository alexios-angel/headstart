// What adds elements to a flat container, and what takes them away.
#include "../flats.hpp"

#include <headstart/set.hpp>

namespace hs = headstart;

CONSTEXPR_20_TEST(flat_set, adds_elements) {
  with_each_flat([](auto &all) { adds_elements(all); });
}
CONSTEXPR_20_TEST(flat_set, takes_a_hint) {
  with_each_flat([](const auto &none) {
    using flat = hs::remove_cvref_t<decltype(none)>;
    takes_each_hint<flat>({});
    takes_each_hint<flat>({4});
    takes_each_hint<flat>({1, 3, 5, 6});
  });
}
CONSTEXPR_20_TEST(flat_set, takes_a_hint_among_equal_keys) {
  with_each_flat([](const auto &none) {
    takes_each_hint<hs::remove_cvref_t<decltype(none)>>({2, 2, 4, 4, 4});
  });
}

CONSTEXPR_20_TEST(flat_set, takes_elements_away) {
  with_each_flat([](auto &all) {
    takes_elements_away(all);
    takes_a_row_away(all);
  });
}
CONSTEXPR_20_TEST(flat_set, takes_away_what_passes_a_test) {
  with_each_flat([](auto &all) { takes_away_what_passes_a_test(all); });
}
CONSTEXPR_20_TEST(flat_set, tells_a_key_from_a_place) {
  hs::flat_set<int, smaller_number> all;
  tells_a_key_from_a_place(all);
}
CONSTEXPR_20_TEST(flat_set, takes_a_key_of_its_own) {
  with_each_flat([](auto &all) { takes_a_key_of_its_own(all); });
}

CONSTEXPR_20_TEST(flat_set, makes_an_element_only_when_it_has_to) {
  hs::flat_set<label, smaller_number> all;
  makes_an_element_only_when_it_has_to(all);
  CHECK_EQ(all.begin()->number, 1);
}
// Without such a comparison, there has to be an element first.
CONSTEXPR_20_TEST(flat_set, makes_an_element_of_other_types) {
  hs::flat_set<hs::vector<int>> rows;
  CHECK(rows.insert({1, 2}).second);
  CHECK(rows.emplace(2, 1).second);
  CHECK(!rows.emplace(2, 1).second);
  CHECK(!rows.insert({1, 1}).second);
  CHECK(rows.emplace().second);
  CHECK_EQ(rows.size(), 3U);
  hs::flat_multiset<long> numbers;
  numbers.insert(1);
  numbers.insert(numbers.begin(), 1);
  CHECK_EQ(numbers.count(1), 2U);
}
// The new element is a copy of one that moves out of the way.
CONSTEXPR_20_TEST(flat_set, adds_a_copy_of_its_own) {
  using row = hs::vector<int>;
  hs::flat_multiset<row> all{row{1, 2, 3}, row{4}};
  for (int i = 0; i < 5; ++i) {
    all.insert(*all.begin());
    all.emplace_hint(all.begin(), all.begin()[1]);
  }
  CHECK_EQ(all.count(row{1, 2, 3}), 11U);
  CHECK_EQ(all.size(), 12U);
}

namespace {
/// Cards are compared by their numbers, so one can tell equal ones apart.
struct card {
  int number;
  int color;
  friend constexpr bool operator<(const card &a, const card &b) {
    return a.number < b.number;
  }
};
/// Adds many cards at once to a container that has some, and to another one
/// of nodes one by one. Both have to be the same then.
template <class Flat, class Tree>
HEADSTART_CONSTEXPR20 void adds_many(int before, int more) {
  hs::vector<card> cards;
  for (int i = 0; i < before + more; ++i) {
    cards.push_back({(i * 7 + 5) % 10, i}); // Some go in front of the first.
  }
  Flat all(cards.begin(), cards.begin() + before);
  Tree tree(cards.begin(), cards.begin() + before);
  all.insert(cards.begin() + before, cards.end());
  for (int i = before; i < before + more; ++i) {
    tree.insert(cards[static_cast<hs::size_t>(i)]);
  }
  CHECK_EQ(all.size(), tree.size());
  auto at = all.begin();
  for (const card &one : tree) {
    CHECK_EQ(at->number, one.number);
    CHECK_EQ(at->color, one.color);
    ++at;
  }
}
/// A few are inserted one by one, and many are sorted first.
template <class Flat, class Tree>
HEADSTART_CONSTEXPR20 void adds_few_and_many(int most) {
  for (int before = 0; before <= most; before = 2 * before + 1) {
    for (int more = 0; more <= most; more = 2 * more + 1) {
      adds_many<Flat, Tree>(before, more);
      adds_many<Flat, Tree>(before, more + 1);
    }
  }
}
} // namespace
CONSTEXPR_20_TEST(flat_set, adds_many_at_once) {
  adds_few_and_many<hs::flat_set<card>, hs::set<card>>(7);
  adds_few_and_many<hs::flat_multiset<card>, hs::multiset<card>>(7);
  adds_many<hs::flat_set<card>, hs::set<card>>(6, 15);
  adds_many<hs::flat_multiset<card>, hs::multiset<card>>(6, 15);
}
TEST(flat_set, adds_very_many_at_once) {
  adds_few_and_many<hs::flat_set<card>, hs::set<card>>(300);
  adds_few_and_many<hs::flat_multiset<card>, hs::multiset<card>>(300);
}

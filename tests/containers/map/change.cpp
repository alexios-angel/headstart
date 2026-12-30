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

namespace {
/// The place of the element with this number, or the end.
template <class C>
constexpr typename C::const_iterator nth(const C &all, hs::size_t number) {
  auto at = all.begin();
  for (; number > 0; --number) {
    ++at;
  }
  return at;
}
/// Adds a key with this place as a hint. That has to do the same as without.
template <class C>
HEADSTART_CONSTEXPR20 void takes_hint(const C &old, int key, hs::size_t place) {
  C all = old;
  C without = old;
  without.insert(element<C>(key));
  const auto one = all.insert(nth(all, place), element<C>(key));
  CHECK_EQ(key_of(*one), key);
  CHECK(all == without);
  CHECK_EQ(digits(all), digits(without));
}
/// Tries each place as a hint for each key, of which `keys` has some.
template <class C>
HEADSTART_CONSTEXPR20 void takes_each_hint(std::initializer_list<int> keys) {
  C all;
  for (const int key : keys) {
    all.insert(element<C>(key));
  }
  for (int key = 0; key < 8; ++key) {
    for (hs::size_t place = 0; place <= all.size(); ++place) {
      takes_hint(all, key, place);
    }
  }
}
} // namespace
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
// Among equal keys, the new element is as near to the hint as possible.
CONSTEXPR_20_TEST(map, puts_an_equal_key_near_the_hint) {
  using many = hs::multimap<int, int>;
  const auto values = [](const many &all) {
    long number = 0;
    for (const auto &one : all) {
      number = number * 10 + one.second;
    }
    return number;
  };
  const many all{{0, 0}, {1, 1}, {2, 2}, {2, 3}, {3, 4}, {4, 5}};
  const long expected[] = {192345, 192345, 192345, 129345,
                           123945, 123945, 123945};
  for (hs::size_t place = 0; place <= 6; ++place) {
    many copy = all;
    copy.emplace_hint(nth(copy, place), 2, 9);
    CHECK_EQ(values(copy), expected[place]);
  }
  many copy = all;
  copy.emplace(2, 9);
  CHECK_EQ(values(copy), 123945);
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

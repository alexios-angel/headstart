// What adds elements to a tree, and what takes them away.
#include "../trees.hpp"

#include <headstart/vector.hpp>

namespace hs = headstart;

namespace {
/// What insert() gives: the place of the element, and whether it is new if that
/// is told.
template <class It>
constexpr bool tells(const hs::pair<It, bool> &done, int key, bool is_new) {
  return key_of(*done.first) == key && done.second == is_new;
}
template <class It>
constexpr bool tells(const It &done, int key, bool /*is_new*/) {
  return key_of(*done) == key;
}
/// One number for trees that have a key once, and another one for the others.
template <class C> constexpr int once_or_many(int once, int many) {
  using added = decltype(hs::declval<C &>().insert(element<C>(1)));
  return hs::is_same_v<added, typename C::iterator> ? many : once;
}
} // namespace

CONSTEXPR_20_TEST(map, adds_elements) {
  with_each_tree([](auto &all) {
    using tree = hs::remove_cvref_t<decltype(all)>;
    const auto two = element<tree>(2);
    CHECK(tells(all.insert(two), 2, true));
    CHECK(tells(all.insert(two), 2, false));
    CHECK(tells(all.insert(element<tree>(1)), 1, true));
    CHECK(tells(all.emplace(element<tree>(3)), 3, true));
    CHECK(tells(all.emplace(two), 2, false));
    CHECK_EQ(digits(all), once_or_many<tree>(123, 12223));
    all.insert({element<tree>(5), element<tree>(4), element<tree>(5)});
    CHECK_EQ(digits(all), once_or_many<tree>(12345, 12223455));
    const hs::vector<typename tree::value_type> more{element<tree>(7),
                                                     element<tree>(6)};
    all = {};
    all.insert(more.begin(), more.end());
    all.insert_range(more);
    CHECK_EQ(digits(all), once_or_many<tree>(67, 6677));
  });
}

// A key may come as a part of a pair of other types, or be made of something
// else, for which there has to be an element first.
CONSTEXPR_20_TEST(map, adds_what_becomes_an_element) {
  hs::map<long, long> all;
  CHECK(all.emplace(1, 10).second);
  CHECK(all.emplace(2L, 20).second);
  CHECK(!all.emplace(2L, 21).second);
  CHECK(!all.emplace(2, 22).second);
  CHECK(all.insert(hs::pair<int, int>(3, 30)).second);
  CHECK(all.insert(hs::pair<long, int>(4, 40)).second);
  CHECK(!all.insert(hs::pair<const long, int>(4, 41)).second);
  CHECK(all.insert({5, 50}).second);
  CHECK(all.emplace(hs::piecewise_construct, hs::tuple<int>(6),
                    hs::tuple<int>(60))
            .second);
  CHECK(all.emplace().second);
  CHECK(!all.emplace().second);
  CHECK_EQ(all.insert(all.begin(), hs::pair<int, int>(7, 70))->second, 70);
  CHECK_EQ(all.size(), 8U);
  for (long i = 0; i < 8; ++i) {
    CHECK_EQ(all.at(i), i * 10);
  }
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
    using tree = hs::remove_cvref_t<decltype(all)>;
    all = {element<tree>(1), element<tree>(2), element<tree>(2),
           element<tree>(3), element<tree>(4), element<tree>(5)};
    CHECK_EQ(static_cast<int>(all.erase(2)), once_or_many<tree>(1, 2));
    CHECK_EQ(all.erase(2), 0U);
    CHECK_EQ(all.erase(9), 0U);
    CHECK_EQ(key_of(*all.erase(all.begin())), 3);
    CHECK_EQ(key_of(*all.erase(all.cbegin())), 4);
    CHECK(all.erase(--all.end()) == all.end());
    CHECK_EQ(digits(all), 4);
    all = {element<tree>(1), element<tree>(2), element<tree>(3),
           element<tree>(4)};
    CHECK_EQ(key_of(*all.erase(++all.begin(), --all.end())), 4);
    CHECK_EQ(digits(all), 14);
    CHECK_EQ(key_of(*all.erase(all.begin(), all.begin())), 1);
    CHECK(all.erase(all.begin(), all.end()) == all.end());
    CHECK_EQ(digits(all), 0);
    all.clear();
    CHECK_EQ(digits(all), 0);
  });
}
CONSTEXPR_20_TEST(map, takes_away_what_passes_a_test) {
  with_each_tree([](auto &all) {
    using tree = hs::remove_cvref_t<decltype(all)>;
    for (int i = 1; i < 10; ++i) {
      all.insert(element<tree>(i));
    }
    const auto is_even = [](const auto &one) { return key_of(one) % 2 == 0; };
    CHECK_EQ(erase_if(all, is_even), 4U);
    CHECK_EQ(digits(all), 13579);
    CHECK_EQ(erase_if(all, is_even), 0U);
    CHECK_EQ(erase_if(all, [](const auto &) { return true; }), 5U);
    CHECK_EQ(digits(all), 0);
  });
}
// The key may be that of an element that goes.
CONSTEXPR_20_TEST(map, takes_a_key_of_its_own) {
  hs::multimap<int, int> all{{1, 1}, {2, 2}, {2, 3}, {3, 4}};
  CHECK_EQ(all.erase((++all.begin())->first), 2U);
  hs::map<int, int> once(all.begin(), all.end());
  CHECK_EQ(once.erase(once.begin()->first), 1U);
  once.insert(*once.begin());
  CHECK_EQ(digits(once), 3);
}

// Elements stay where they are, whatever happens to the others.
CONSTEXPR_20_TEST(map, never_moves_an_element) {
  hs::map<int, int> all{{50, 50}};
  const int *const place = &all.at(50);
  for (int i = 0; i < 30; ++i) {
    all.emplace(i * 7 % 100, i);
  }
  for (int i = 0; i < 100; ++i) {
    all.erase(i == 50 ? 100 : i);
  }
  CHECK(&all.at(50) == place);
  CHECK_EQ(all.size(), 1U);
}

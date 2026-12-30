#ifndef HEADSTART_TESTS_CONTAINERS_SORTED_HPP
#define HEADSTART_TESTS_CONTAINERS_SORTED_HPP

/// \file
/// What the tests of all containers share that sort their elements by the keys:
/// those with nodes and the flat ones.

#include "keyed.hpp"

/// Where the key of the first element is in memory.
template <class C> constexpr const int *first_key(const C &all) {
  if constexpr (is_a_set<C>) {
    return &*all.begin();
  } else {
    return &all.begin()->first;
  }
}

template <class C> HEADSTART_CONSTEXPR20 void copies_and_moves(C &first) {
  first = {element<C>(1), element<C>(3), element<C>(2)};
  const int *const place = first_key(first);
  C copy = first;
  CHECK(copy == first);
  CHECK(first_key(copy) != place);
  C moved = static_cast<C &&>(first);
  CHECK(first_key(moved) == place);
  CHECK_EQ(digits(first), 0); // NOLINT(bugprone-use-after-move)
  first.insert(element<C>(7));
  CHECK_EQ(digits(first), 7);
  first = copy;
  CHECK(first == copy);
  copy = static_cast<C &&>(moved);
  CHECK(first_key(copy) == place);
  CHECK_EQ(digits(moved), 0); // NOLINT(bugprone-use-after-move)
  copy = {element<C>(5), element<C>(4)};
  CHECK_EQ(digits(copy), 45);
  copy = {};
  CHECK_EQ(digits(copy), 0);
  C &same = first;
  first = same;
  CHECK_EQ(digits(first), 123);
  swap(first, copy);
  CHECK_EQ(digits(copy), 123);
  CHECK_EQ(digits(first), 0);
}

/// Compares two numbers by the rest that a division leaves.
struct by_rest {
  int divisor;
  constexpr explicit by_rest(int number) : divisor(number) {}
  constexpr bool operator()(int a, int b) const {
    return a % divisor < b % divisor;
  }
};
/// The comparison comes along with the elements. A set of numbers has it.
template <class Set> HEADSTART_CONSTEXPR20 void has_a_comparison_of_its_own() {
  Set tens(by_rest(10));
  tens.insert({31, 12, 21});
  CHECK_EQ(tens.size(), 2U);
  CHECK_EQ(tens.key_comp().divisor, 10);
  CHECK_EQ(tens.value_comp().divisor, 10);
  Set hundreds({131, 12, 21}, by_rest(100));
  hundreds = tens;
  CHECK_EQ(hundreds.key_comp().divisor, 10);
  Set sevens(by_rest(7));
  sevens.swap(hundreds);
  CHECK_EQ(hundreds.key_comp().divisor, 7);
  CHECK_EQ(*sevens.begin(), 31);
  hundreds = static_cast<Set &&>(sevens);
  CHECK_EQ(hundreds.key_comp().divisor, 10);
  const Set moved(static_cast<Set &&>(hundreds));
  CHECK_EQ(moved.key_comp().divisor, 10);
}

/// Compares what a container finds with what one sees who looks at all
/// elements.
template <class C> HEADSTART_CONSTEXPR20 void finds(const C &all, int key) {
  headstart::size_t smaller = 0;
  headstart::size_t equal = 0;
  for (const auto &one : all) {
    smaller += all.key_comp()(key_of(one), key) ? 1 : 0;
    equal += key_of(one) == key ? 1 : 0;
  }
  const auto lower = nth(all, smaller);
  const auto upper = nth(all, smaller + equal);
  CHECK(all.lower_bound(key) == lower);
  CHECK(all.upper_bound(key) == upper);
  CHECK(all.equal_range(key).first == lower);
  CHECK(all.equal_range(key).second == upper);
  CHECK(all.find(key) == (equal != 0 ? lower : all.end()));
  CHECK_EQ(all.contains(key), equal != 0);
  CHECK_EQ(all.count(key), equal);
}
template <class C>
HEADSTART_CONSTEXPR20 void finds_each_key(const C &none, int count = 20) {
  C all = none;
  for (int i = 0; i < count; ++i) {
    for (int key = -1; key < 2 * count + 2; ++key) {
      finds(all, key);
    }
    all.insert(element<C>(i * 7 % count * 2));
    all.insert(element<C>(i * 3 % count * 2));
  }
}
/// A comparison of which no container knows anything.
struct by_value {
  constexpr bool operator()(int a, int b) const { return a < b; }
};
/// The other form of each function, for a map that isn't const.
template <class Multimap>
HEADSTART_CONSTEXPR20 void finds_a_key_to_change_its_value() {
  Multimap all{{1, 1}, {2, 2}, {2, 3}, {3, 4}};
  all.find(2)->second = 5;
  all.lower_bound(3)->second = 6;
  --all.upper_bound(2)->second;
  auto [first, last] = all.equal_range(2);
  for (; first != last; ++first) {
    first->second += 10;
  }
  CHECK((all == Multimap{{1, 1}, {2, 15}, {2, 13}, {3, 5}}));
}

/// Nothing can become a word but another word. Its first letter can be asked
/// for.
struct word {
  char letters[3];
  friend constexpr bool operator<(const word &a, const word &b) {
    return a.letters[0] != b.letters[0] ? a.letters[0] < b.letters[0]
                                        : a.letters[1] < b.letters[1];
  }
  friend constexpr bool operator<(const word &a, char b) {
    return a.letters[0] < b;
  }
  friend constexpr bool operator<(char a, const word &b) {
    return a < b.letters[0];
  }
};
/// Several elements of a set of words may be equal to something else than an
/// element.
template <class Set> HEADSTART_CONSTEXPR20 void finds_what_is_no_key() {
  Set words{word{"ab"}, word{"ba"}, word{"bc"}, word{"bd"}, word{"ca"}};
  CHECK_EQ(words.count('b'), 3U);
  CHECK_EQ(words.count('x'), 0U);
  CHECK(words.contains('c'));
  CHECK(!words.contains('x'));
  CHECK_EQ(words.find('b')->letters[1], 'a');
  CHECK_EQ(words.lower_bound('b')->letters[1], 'a');
  CHECK_EQ(words.upper_bound('b')->letters[0], 'c');
  auto [first, last] = words.equal_range('b');
  CHECK_EQ((++first)->letters[1], 'c');
  CHECK_EQ(last->letters[0], 'c');
  CHECK_EQ(words.erase('b'), 3U);
  CHECK_EQ(words.size(), 2U);
}

/// Adds a key with this place as a hint. That has to do the same as without.
template <class C>
HEADSTART_CONSTEXPR20 void takes_hint(const C &old, int key,
                                      headstart::size_t place) {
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
    for (headstart::size_t place = 0; place <= all.size(); ++place) {
      takes_hint(all, key, place);
    }
  }
}
/// Among equal keys, the new element is as near to the hint as possible.
template <class Multimap>
HEADSTART_CONSTEXPR20 void puts_an_equal_key_near_the_hint() {
  const auto values = [](const Multimap &all) {
    long number = 0;
    for (const auto &one : all) {
      number = number * 10 + one.second;
    }
    return number;
  };
  const Multimap all{{0, 0}, {1, 1}, {2, 2}, {2, 3}, {3, 4}, {4, 5}};
  const long expected[] = {192345, 192345, 192345, 129345,
                           123945, 123945, 123945};
  for (headstart::size_t place = 0; place <= 6; ++place) {
    Multimap copy = all;
    copy.emplace_hint(nth(copy, place), 2, 9);
    CHECK_EQ(values(copy), expected[place]);
  }
  Multimap copy = all;
  copy.emplace(2, 9);
  CHECK_EQ(values(copy), 123945);
}

/// Compares whole containers. They are compared element by element.
template <class C> HEADSTART_CONSTEXPR20 void compares_all(const C &none) {
  const C some{element<C>(1), element<C>(2)};
  CHECK(some == C(some));
  is_smaller(none, some);
  is_smaller(some, C{element<C>(1), element<C>(3)});
  is_smaller(some, C{element<C>(1), element<C>(2), element<C>(3)});
  is_smaller(C{element<C>(1), element<C>(2), element<C>(9)},
             C{element<C>(1), element<C>(3)});
}

#endif

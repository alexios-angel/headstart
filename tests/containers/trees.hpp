#ifndef HEADSTART_TESTS_CONTAINERS_TREES_HPP
#define HEADSTART_TESTS_CONTAINERS_TREES_HPP

/// \file
/// What the tests of map, multimap, set and multiset share.

#include "check.hpp"

#include <headstart/map.hpp>
#include <headstart/set.hpp>

/// An element with this key for any of the four, and the key of an element.
template <class C>
constexpr typename C::value_type element(int key, int value = 0) {
  if constexpr (headstart::is_same_v<typename C::key_type,
                                     typename C::value_type>) {
    static_cast<void>(value);
    return key;
  } else {
    return {key, value};
  }
}
constexpr int key_of(int key) { return key; }
template <class M>
constexpr int key_of(const headstart::pair<const int, M> &one) {
  return one.first;
}
/// The keys in their order, as digits of a number. Looks from both ends.
template <class C> HEADSTART_CONSTEXPR20 long long digits(const C &all) {
  long long number = 0;
  headstart::size_t count = 0;
  for (const auto &one : all) {
    number = number * 10 + key_of(one);
    ++count;
  }
  CHECK_EQ(count, all.size());
  CHECK_EQ(all.empty(), count == 0);
  long long back = 0;
  long long power = 1;
  for (auto at = all.rbegin(); at != all.rend(); ++at) {
    back += power * key_of(*at);
    power *= 10;
  }
  CHECK_EQ(number, back);
  return number;
}

/// Checks a type that the compiler has found.
template <class Expected, class T> constexpr void is_a(const T & /*value*/) {
  static_assert(headstart::is_same_v<T, Expected>);
}

/// Calls a function with each kind of tree. It gets a reference, because clang
/// 11 forgets in a constant what a function does to a parameter.
template <class Test> HEADSTART_CONSTEXPR20 void with_each_tree(Test test) {
  headstart::map<int, int> map;
  headstart::multimap<int, int> multimap;
  headstart::set<int> set;
  headstart::multiset<int> multiset;
  test(map);
  test(multimap);
  test(set);
  test(multiset);
}

/// A key that can be compared with a number, and that counts how many were made
/// of one.
struct label {
  int number;
  int *made;
  constexpr label(int of, int *counter) : number(of), made(counter) { ++*made; }
  friend constexpr bool operator<(const label &a, const label &b) {
    return a.number < b.number;
  }
  friend constexpr bool operator<(const label &a, int b) {
    return a.number < b;
  }
  friend constexpr bool operator<(int a, const label &b) {
    return a < b.number;
  }
};
/// Something of which a label can be made, and which is compared as one.
struct ask {
  int number;
  int *made;
  constexpr operator label() const { return {number, made}; }
  friend constexpr bool operator<(const label &a, const ask &b) {
    return a.number < b.number;
  }
  friend constexpr bool operator<(const ask &a, const label &b) {
    return a.number < b.number;
  }
};

#endif

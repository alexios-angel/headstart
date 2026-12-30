#ifndef HEADSTART_TESTS_CONTAINERS_TABLES_HPP
#define HEADSTART_TESTS_CONTAINERS_TABLES_HPP

/// \file
/// What the tests of unordered_map, unordered_multimap, unordered_set and
/// unordered_multiset share.

#include "keyed.hpp"

#include <headstart/unordered_map.hpp>
#include <headstart/unordered_set.hpp>

/// Calls a function with each kind of table, by reference as in trees.hpp.
template <class Test> HEADSTART_CONSTEXPR20 void with_each_table(Test test) {
  headstart::unordered_map<int, int> map;
  headstart::unordered_multimap<int, int> multimap;
  headstart::unordered_set<int> set;
  headstart::unordered_multiset<int> multiset;
  test(map);
  test(multimap);
  test(set);
  test(multiset);
}

/// Another hash than that of int, so that a table has another type.
struct opposite_hash {
  constexpr headstart::size_t operator()(int key) const {
    return static_cast<headstart::size_t>(~key);
  }
};
/// Hashes that are as bad as can be: with `Kinds` numbers for all keys.
template <int Kinds> struct bad_hash {
  constexpr headstart::size_t operator()(int key) const {
    return static_cast<headstart::size_t>(key % Kinds);
  }
};

template <> struct headstart::hash<ticket> {
  constexpr size_t operator()(const ticket &one) const {
    return static_cast<size_t>(one.number);
  }
};

#endif

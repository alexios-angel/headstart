#ifndef HEADSTART_TESTS_CONTAINERS_TREES_HPP
#define HEADSTART_TESTS_CONTAINERS_TREES_HPP

/// \file
/// What the tests of map, multimap, set and multiset share.

#include "sorted.hpp"

#include <headstart/map.hpp>
#include <headstart/set.hpp>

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

#endif

#ifndef HEADSTART_TESTS_CONTAINERS_IN_ARRAYS_HPP
#define HEADSTART_TESTS_CONTAINERS_IN_ARRAYS_HPP

/// \file
/// The functions that a container has from its layers, called for the second
/// container of an array. Visual Studio can't cast from a base class to such an
/// object in a constant, so the layers have to do without that.

#include "check.hpp"

#include <headstart/utility.hpp>

/// Adds and takes away, so that `one` has 1, 3, 4 and 5 at the end.
template <class C> HEADSTART_CONSTEXPR20 void change_sequence(C &one) {
  const int three = 3;
  const int numbers[] = {4, 5};
  CHECK(one.empty());
  one.push_back(three);
  one.push_back(9);
  one.insert(one.begin(), 1);
  one.insert(one.begin(), three);
  one.insert(one.end(), numbers, numbers + 2);
  one.insert(one.end(), {9, 9});
  one.insert_range(one.end(), numbers);
  one.append_range(numbers);
  CHECK_EQ(one.size(), 12U);
  one.erase(one.begin());
  CHECK_EQ(erase(one, 9), 3U);
  CHECK_EQ(erase_if(one, [](int i) { return i > 3; }), 6U);
  one.append_range(numbers);
}
template <class C> HEADSTART_CONSTEXPR20 void change_second_sequence() {
  C both[2]{{}, {}};
  C &one = both[1];
  change_sequence(one);
  CHECK_EQ(one.front(), 1);
  CHECK_EQ(one.back(), 5);
  CHECK_EQ(*one.rbegin(), 5);
  CHECK_EQ(*--one.rend(), 1);
  CHECK(one.cbegin() != one.cend());
  CHECK(one.max_size() > 1000U);
  CHECK(one.get_allocator() == both[0].get_allocator());

  both[0] = one;
  CHECK(one == both[0]);
  one.assign({1, 4});
  CHECK(both[0] < one);
  one.swap(both[0]);
  CHECK_EQ(one.size(), 4U);
  one = both[0];
  CHECK(one == both[0]);
  one = C{7};
  one = headstart::move(both[0]);
  CHECK_EQ(one.back(), 4);
  one = {5, 6, 7};
  one.assign(both[0].begin(), both[0].end());
  CHECK(one.empty());
}

#endif

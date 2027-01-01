#ifndef HEADSTART_TESTS_TEXT_IN_ARRAYS_HPP
#define HEADSTART_TESTS_TEXT_IN_ARRAYS_HPP

/// \file
/// What every text can be asked, for the second text of an array. Visual Studio
/// can't cast from a base class to such an object in a constant, so the layers
/// have to do without that.

#include "check.hpp"

/// The second one is "Ada Lovelace", and the first one is smaller.
template <class Text> constexpr void ask_second(const Text (&both)[2]) {
  const Text &one = both[1];
  CHECK_EQ(one.length(), 12U);
  CHECK(!one.empty());
  CHECK(one.max_size() > 1000U);
  CHECK_EQ(one.front(), 'A');
  CHECK_EQ(one.back(), 'e');
  CHECK_EQ(one[4], 'L');
  CHECK_EQ(one.at(5), 'o');
  CHECK_EQ(*one.cbegin(), 'A');
  CHECK_EQ(*one.rbegin(), 'e');
  CHECK(one.starts_with("Ada"));
  CHECK(one.ends_with('e'));
  CHECK(one.contains("Love"));
  CHECK_EQ(one.find("Love"), 4U);
  CHECK_EQ(one.rfind('a'), 9U);
  CHECK_EQ(one.find_first_of("vl"), 6U);
  CHECK_EQ(one.find_last_not_of("ec"), 9U);
  CHECK(one.compare("Ada") > 0);
  CHECK(one.substr(4) == "Lovelace");
  char letters[3] = {};
  CHECK_EQ(one.copy(letters, 3), 3U);
  CHECK_EQ(letters[2], 'a');
  CHECK(both[0] < one);
  CHECK(both[0] != one);
}

#endif

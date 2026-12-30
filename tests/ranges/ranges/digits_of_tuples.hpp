// What tuples show, as one number: (1, 2) is 12, and (1, 2) and (3, 4) are
// 1234.
#ifndef HEADSTART_TESTS_DIGITS_OF_TUPLES_HPP
#define HEADSTART_TESTS_DIGITS_OF_TUPLES_HPP

#include <headstart/tuple.hpp>

template <class Tuple>
constexpr int digits_of_tuple(const Tuple &one, int all = 0) {
  const auto add = [&all](const auto &...parts) {
    ((all = all * 10 + static_cast<int>(parts)), ...);
  };
  headstart::apply(add, one);
  return all;
}
template <class Range> constexpr int digits_of_tuples(Range &&tuples) {
  int all = 0;
  for (auto &&one : tuples) {
    all = digits_of_tuple(one, all);
  }
  return all;
}

#endif

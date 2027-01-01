#ifndef HEADSTART_TESTS_CONTAINERS_PAGES_HPP
#define HEADSTART_TESTS_CONTAINERS_PAGES_HPP

/// \file
/// Elements for a deque, which has pages of 1024 bytes.

#include "check.hpp"

#include <headstart/deque.hpp>

/// A page has only eight of these, so a few are enough for several pages.
struct alignas(128) large {
  int value = 0;

  constexpr large() = default;
  constexpr large(int number) : value(number) {}
  friend constexpr bool operator==(const large &a, const large &b) {
    return a.value == b.value;
  }
  friend constexpr bool operator!=(const large &a, const large &b) {
    return a.value != b.value;
  }
  friend constexpr bool operator<(const large &a, const large &b) {
    return a.value < b.value;
  }
  /// For same.hpp.
  friend constexpr unsigned long long number(const large &a) {
    return static_cast<unsigned long long>(a.value) + 1000;
  }
  PADDED
};

/// The numbers from `first` to `last`, where the front half comes from the
/// back to the front. So the first element isn't at the beginning of a page.
HEADSTART_CONSTEXPR20 headstart::deque<large> numbers(int first, int last) {
  headstart::deque<large> all;
  const int middle = first + (last - first) / 2;
  for (int i = middle; i <= last; ++i) {
    all.push_back(i);
  }
  for (int i = middle - 1; i >= first; --i) {
    all.push_front(i);
  }
  return all;
}

#endif

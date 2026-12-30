// What a range shows, as one number that a test can compare: 1, 2 and 3 are
// 123, and the parts {1, 2} and {3} are 12030.
#ifndef HEADSTART_TESTS_DIGITS_HPP
#define HEADSTART_TESTS_DIGITS_HPP

template <class Range> constexpr int digits(Range &&range, int all = 0) {
  for (int n : range) {
    all = all * 10 + n;
  }
  return all;
}
template <class Range> constexpr int digits_of_parts(Range &&parts) {
  int all = 0;
  for (auto &&part : parts) {
    all = digits(part, all) * 10;
  }
  return all;
}

/// From the last one to the first, on the way back.
template <class Range> constexpr int digits_backwards(Range &&range) {
  auto it = range.begin();
  while (it != range.end()) {
    ++it;
  }
  int all = 0;
  while (it != range.begin()) {
    all = all * 10 + *--it;
  }
  return all;
}

#endif

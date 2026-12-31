#ifndef HEADSTART_TESTS_NUMERICS_RANDOM_LISTED_HPP
#define HEADSTART_TESTS_NUMERICS_RANDOM_LISTED_HPP

#include <headstart/type_traits.hpp>

/// \file
/// Generators whose numbers a test can choose.

/// Gives the numbers of a list, from 0 to `Most`.
template <unsigned long long Most> struct listed {
  using result_type = unsigned long long;
  static constexpr result_type min() { return 0; }
  static constexpr result_type max() { return Most; }
  constexpr result_type operator()() { return *next++; }
  const unsigned long long *next;
};

/// Gives numbers that generate_canonical() makes the parts of 1 in a list of.
struct listed_parts {
  using result_type = unsigned long long;
  static constexpr result_type min() { return 0; }
  static constexpr result_type max() { return ~0ULL; }
  constexpr result_type operator()() {
    return static_cast<result_type>(*next++ * 0x1p53) << 11U;
  }
  const double *next;
};

/// Whether a distribution gave the number that it always gives. i386 calculates
/// with more digits than a double has, so there the last ones may differ.
template <class T> constexpr bool is_promised(T number, T expected) {
#if defined(__FLT_EVAL_METHOD__) && __FLT_EVAL_METHOD__ == 2
  if constexpr (headstart::is_floating_point_v<T>) {
    const T off = number < expected ? expected - number : number - expected;
    return off <= (expected < 0 ? -expected : expected) * T(1e-13);
  }
#endif
  return number == expected;
}

#endif

#ifndef HEADSTART_TESTS_NUMERICS_RANDOM_LISTED_HPP
#define HEADSTART_TESTS_NUMERICS_RANDOM_LISTED_HPP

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

#endif

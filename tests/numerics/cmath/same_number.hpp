#ifndef HEADSTART_TESTS_SAME_NUMBER_HPP
#define HEADSTART_TESTS_SAME_NUMBER_HPP

#include "check.hpp"

#include <headstart/cmath.hpp>

namespace hs = headstart;

inline constexpr double inf = __builtin_huge_val();
inline constexpr double not_a_number = __builtin_nan("");
inline constexpr double half_pi = 1.57079632679489661923;

/// Whether two numbers are the same one. -0 isn't 0, and a NaN is a NaN.
template <class A, class B> constexpr bool is_same_number(A a, B b) {
  static_assert(hs::is_same_v<A, B>);
  return hs::isnan(a) ? hs::isnan(b)
                      : a == b && hs::signbit(a) == hs::signbit(b);
}
#define CHECK_SAME(...) CHECK(is_same_number(__VA_ARGS__))

#endif

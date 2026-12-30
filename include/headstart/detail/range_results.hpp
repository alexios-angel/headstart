#ifndef HEADSTART_DETAIL_RANGE_RESULTS_HPP
#define HEADSTART_DETAIL_RANGE_RESULTS_HPP

#include "../concepts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What the algorithms for ranges give back when it is more than one thing,
/// such as how far they have come in each range.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

// Each of them becomes the same one with other types if its members can.
// NOLINTBEGIN(bugprone-macro-parentheses): they are names.
#define HEADSTART_RESULT_OF_TWO(name, first, second)                           \
  template <class A, class B> struct name {                                    \
    HEADSTART_NO_UNIQUE_ADDRESS A first;                                       \
    HEADSTART_NO_UNIQUE_ADDRESS B second;                                      \
    template <class A2, class B2>                                              \
      requires convertible_to<const A &, A2> && convertible_to<const B &, B2>  \
    constexpr operator name<A2, B2>() const & {                                \
      return {first, second};                                                  \
    }                                                                          \
    template <class A2, class B2>                                              \
      requires convertible_to<A, A2> && convertible_to<B, B2>                  \
    constexpr operator name<A2, B2>() && {                                     \
      return {static_cast<A &&>(first), static_cast<B &&>(second)};            \
    }                                                                          \
  }
#define HEADSTART_RESULT_OF_THREE(name, first, second, third)                  \
  template <class A, class B, class C> struct name {                           \
    HEADSTART_NO_UNIQUE_ADDRESS A first;                                       \
    HEADSTART_NO_UNIQUE_ADDRESS B second;                                      \
    HEADSTART_NO_UNIQUE_ADDRESS C third;                                       \
    template <class A2, class B2, class C2>                                    \
      requires convertible_to<const A &, A2> &&                                \
               convertible_to<const B &, B2> && convertible_to<const C &, C2>  \
    constexpr operator name<A2, B2, C2>() const & {                            \
      return {first, second, third};                                           \
    }                                                                          \
    template <class A2, class B2, class C2>                                    \
      requires convertible_to<A, A2> && convertible_to<B, B2> &&               \
               convertible_to<C, C2>                                           \
    constexpr operator name<A2, B2, C2>() && {                                 \
      return {static_cast<A &&>(first), static_cast<B &&>(second),             \
              static_cast<C &&>(third)};                                       \
    }                                                                          \
  }

// NOLINTEND(bugprone-macro-parentheses)

/// How far an algorithm has read, and the function that it got.
HEADSTART_RESULT_OF_TWO(in_fun_result, in, fun);
/// How far it has read in two ranges.
HEADSTART_RESULT_OF_TWO(in_in_result, in1, in2);
/// How far it has read, and how far it has written.
HEADSTART_RESULT_OF_TWO(in_out_result, in, out);
/// How far it has read, and what it has computed.
HEADSTART_RESULT_OF_TWO(in_value_result, in, value);
/// How far it has written, and which value comes next.
HEADSTART_RESULT_OF_TWO(out_value_result, out, value);
/// How far it has read in two ranges, and how far it has written.
HEADSTART_RESULT_OF_THREE(in_in_out_result, in1, in2, out);
/// How far it has read, and how far it has written to two places.
HEADSTART_RESULT_OF_THREE(in_out_out_result, in, out1, out2);

/// The smallest and the largest of some values, or where they are.
template <class T> struct min_max_result {
  HEADSTART_NO_UNIQUE_ADDRESS T min;
  HEADSTART_NO_UNIQUE_ADDRESS T max;
  template <class U>
    requires convertible_to<const T &, U>
  constexpr operator min_max_result<U>() const & {
    return {min, max};
  }
  template <class U>
    requires convertible_to<T, U>
  constexpr operator min_max_result<U>() && {
    return {static_cast<T &&>(min), static_cast<T &&>(max)};
  }
};
/// Where a range ends, and whether there was what the algorithm looked for.
template <class It> struct in_found_result {
  HEADSTART_NO_UNIQUE_ADDRESS It in;
  bool found;
  template <class It2>
    requires convertible_to<const It &, It2>
  constexpr operator in_found_result<It2>() const & {
    return {in, found};
  }
  template <class It2>
    requires convertible_to<It, It2>
  constexpr operator in_found_result<It2>() && {
    return {static_cast<It &&>(in), found};
  }
};

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

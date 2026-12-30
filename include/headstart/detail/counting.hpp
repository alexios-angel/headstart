#ifndef HEADSTART_DETAIL_COUNTING_HPP
#define HEADSTART_DETAIL_COUNTING_HPP

#include "find.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// How many elements pass a test, and whether all, some or none of them do.

namespace headstart {
inline namespace HEADSTART_ABI {

/// How many elements have this value.
template <class It, class T = detail::iter_value<It>, class... Never>
[[nodiscard]] constexpr detail::iter_difference<It>
count(It first, It last, const T &value, detail::never<Never>...) {
  detail::iter_difference<It> found = 0;
  for (; first != last; ++first) {
    if (detail::truth(*first == value)) {
      ++found;
    }
  }
  return found;
}
/// How many elements pass a test.
template <class It, class Predicate, class... Never>
[[nodiscard]] constexpr detail::iter_difference<It>
count_if(It first, It last, Predicate passes, detail::never<Never>...) {
  detail::iter_difference<It> found = 0;
  for (; first != last; ++first) {
    if (detail::truth(passes(*first))) {
      ++found;
    }
  }
  return found;
}

namespace detail {
/// Whether a test gives this answer for at least one element. A loop that also
/// says for which one is slower with GCC.
template <bool Answer, class It, class S, class Test>
constexpr bool gives_answer(It first, const S &last, Test &test) {
  detail::may_read_all(first, last);
  HEADSTART_UNROLL_NEXT_LOOP
  for (bool goes_on = first != last; goes_on; goes_on = ++first != last) {
    if (detail::truth(test(*first)) == Answer) {
      return true;
    }
  }
  return false;
}
} // namespace detail
/// Whether every element passes a test. With no elements it is true.
template <class It, class Predicate, class... Never>
[[nodiscard]] constexpr bool all_of(It first, It last, Predicate passes,
                                    detail::never<Never>...) {
  return !detail::gives_answer<false>(first, last, passes);
}
/// Whether at least one element passes a test.
template <class It, class Predicate, class... Never>
[[nodiscard]] constexpr bool any_of(It first, It last, Predicate passes,
                                    detail::never<Never>...) {
  return detail::gives_answer<true>(first, last, passes);
}
/// Whether no element passes a test. With no elements it is true.
template <class It, class Predicate, class... Never>
[[nodiscard]] constexpr bool none_of(It first, It last, Predicate passes,
                                     detail::never<Never>...) {
  return !detail::gives_answer<true>(first, last, passes);
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

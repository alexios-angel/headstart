#ifndef HEADSTART_DETAIL_FIND_HPP
#define HEADSTART_DETAIL_FIND_HPP

#include "rows.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Searching for one element from the beginning.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
/// Whether the elements are numbers in a block, of which a processor can
/// compare several at once with a T, and an element that is equal to a T is
/// one.
template <class It, class T, class Element = block_value<It>>
inline constexpr bool finds_number =
    fits_in_rows<Element> &&
    (is_integer<T> || (is_float<T> && is_same_v<T, Element>));

/// How many elements come before the first one with this value. There has to be
/// an element.
template <class It, class T>
iter_difference<It> count_before(It first, iter_difference<It> count, T value) {
  using element = iter_value<It>;
  const auto wanted = static_cast<element>(value);
  // 300 becomes another number as a char, so no char is equal to it.
  if (!(wanted == value)) {
    return count;
  }
  const element *const begin = __builtin_addressof(*first);
  if constexpr (sizeof(element) == 1) {
    const void *const found = detail::find_byte(
        begin, static_cast<unsigned char>(wanted), static_cast<size_t>(count));
    return found == nullptr ? count
                            : static_cast<const element *>(found) - begin;
  } else {
    return static_cast<iter_difference<It>>(
        detail::find_in_row(begin, begin + count, wanted) - begin);
  }
}

/// The first element for which a test gives this answer, or the end. The end
/// may be of another type than an iterator.
template <bool Answer, class It, class S, class Test>
constexpr It find_answer(It first, const S &last, Test &test) {
  detail::may_read_all(first, last);
  HEADSTART_UNROLL_NEXT_LOOP
  for (bool goes_on = first != last; goes_on; goes_on = ++first != last) {
    if (detail::truth(test(*first)) == Answer) {
      return first;
    }
  }
  return first;
}
} // namespace detail

/// The first element with this value, or the end.
template <class It, class T = detail::iter_value<It>, class... Never>
[[nodiscard]] constexpr It find(It first, It last, const T &value,
                                detail::never<Never>...) {
  if constexpr (detail::finds_number<It, T>) {
    // It takes some time to begin, which a short range isn't worth.
    if (!__builtin_is_constant_evaluated() && last - first >= 16) {
      return first + detail::count_before(first, last - first, value);
    }
  }
  detail::may_read_all(first, last);
  HEADSTART_UNROLL_NEXT_LOOP
  for (bool goes_on = first != last; goes_on; goes_on = ++first != last) {
    if (detail::truth(*first == value)) {
      return first;
    }
  }
  return first;
}
/// The first element that passes a test, or the end.
template <class It, class Predicate, class... Never>
[[nodiscard]] constexpr It find_if(It first, It last, Predicate passes,
                                   detail::never<Never>...) {
  return detail::find_answer<true>(first, last, passes);
}
/// The first element that doesn't pass a test, or the end.
template <class It, class Predicate, class... Never>
[[nodiscard]] constexpr It find_if_not(It first, It last, Predicate passes,
                                       detail::never<Never>...) {
  return detail::find_answer<false>(first, last, passes);
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

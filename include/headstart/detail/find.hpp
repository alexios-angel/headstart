#ifndef HEADSTART_DETAIL_FIND_HPP
#define HEADSTART_DETAIL_FIND_HPP

#include "blocks.hpp"
#include "contiguous.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Searching for one element from the beginning.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
/// Whether the elements are numbers of one byte in a block, and T is a number.
template <class It, class T, class Element = block_value<It>>
inline constexpr bool finds_byte =
    is_integer<Element> && is_integer<T> && sizeof(Element) == 1;
template <class It, class T>
inline constexpr bool finds_byte<It, T, void> = false;

/// How many elements come before the first one with this value.
template <class It, class T>
iter_difference<It> count_before(It first, iter_difference<It> count, T value) {
  const auto wanted = static_cast<iter_value<It>>(value);
  // 300 becomes another number as a char, so no char is equal to it.
  if (count == 0 || !(wanted == value)) {
    return count;
  }
  const void *const begin = __builtin_addressof(*first);
  const void *const found = detail::find_byte(
      begin, static_cast<unsigned char>(wanted), static_cast<size_t>(count));
  return found == nullptr ? count
                          : static_cast<const unsigned char *>(found) -
                                static_cast<const unsigned char *>(begin);
}
} // namespace detail

/// The first element with this value, or the end.
template <class It, class T = detail::iter_value<It>, class... Never>
[[nodiscard]] constexpr It find(It first, It last, const T &value,
                                detail::never<Never>...) {
  if constexpr (detail::finds_byte<It, T>) {
    if (!__builtin_is_constant_evaluated()) {
      return first + detail::count_before(first, last - first, value);
    }
  }
  while (first != last && !detail::truth(*first == value)) {
    ++first;
  }
  return first;
}
/// The first element that passes a test, or the end.
template <class It, class Predicate, class... Never>
[[nodiscard]] constexpr It find_if(It first, It last, Predicate passes,
                                   detail::never<Never>...) {
  while (first != last && !detail::truth(passes(*first))) {
    ++first;
  }
  return first;
}
/// The first element that doesn't pass a test, or the end.
template <class It, class Predicate, class... Never>
[[nodiscard]] constexpr It find_if_not(It first, It last, Predicate passes,
                                       detail::never<Never>...) {
  while (first != last && detail::truth(passes(*first))) {
    ++first;
  }
  return first;
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

#ifndef HEADSTART_DETAIL_REMOVE_HPP
#define HEADSTART_DETAIL_REMOVE_HPP

#include "contiguous.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Closing the gaps that unwanted elements leave.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
/// Moves the elements to the front for which goes(iterator) is false. They keep
/// their order.
template <class It, class Test>
constexpr It keep_others(It first, It last, Test goes) {
  while (first != last && !goes(first)) {
    ++first;
  }
  if (first == last) {
    return first;
  }
  It next = first;
  for (++next; next != last; ++next) {
    if (!goes(next)) {
      *first = static_cast<remove_reference_t<iter_reference<It>> &&>(*next);
      ++first;
    }
  }
  return first;
}
} // namespace detail

/// Moves all elements but those with this value to the front. Returns the end
/// of what is left. The container is as long as before.
template <class It, class T = detail::iter_value<It>, class... Never>
[[nodiscard]] constexpr It remove(It first, It last, const T &value,
                                  detail::never<Never>...) {
  if constexpr (detail::is_simple<T> && __is_constructible(T, const T &)) {
    // The value may be one of the elements, which are about to move.
    return detail::keep_others(first, last, [value](const It &it) {
      return detail::truth(*it == value);
    });
  } else {
    return detail::keep_others(first, last, [&value](const It &it) {
      return detail::truth(*it == value);
    });
  }
}
/// Moves all elements to the front that don't pass a test. Returns the end of
/// what is left.
template <class It, class Predicate, class... Never>
[[nodiscard]] constexpr It remove_if(It first, It last, Predicate passes,
                                     detail::never<Never>...) {
  return detail::keep_others(first, last, [&passes](const It &it) {
    return detail::truth(passes(*it));
  });
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

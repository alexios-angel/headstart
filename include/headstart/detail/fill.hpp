#ifndef HEADSTART_DETAIL_FILL_HPP
#define HEADSTART_DETAIL_FILL_HPP

#include "blocks.hpp"
#include "contiguous.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Giving all elements of a range the same value.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
/// Whether the elements are simple values side by side, and T is another simple
/// value that becomes one of them.
template <class It, class T>
inline constexpr bool fills_block =
    is_simple<block_value<It>> && is_simple<T> &&
    __is_trivially_copyable(block_value<It>) &&
    __is_trivially_assignable(iter_reference<It>, const T &);

/// Gives all bytes of a block the same value.
template <class It>
void fill_byte_block(It first, It last, unsigned char value) {
  if (first != last) {
    detail::fill_bytes(__builtin_addressof(*first), value,
                       static_cast<size_t>(last - first));
  }
}
/// The value may be one of the elements, so it comes as a copy.
template <class It>
constexpr void fill_block(It first, It last, const iter_value<It> value) {
  if constexpr (sizeof(value) == 1) {
    if (!__builtin_is_constant_evaluated()) {
      detail::fill_byte_block(first, last, static_cast<unsigned char>(value));
      return;
    }
  }
  for (; first != last; ++first) {
    *first = value;
  }
}
} // namespace detail

/// Gives all elements of a range the same value.
template <class It, class T = detail::iter_value<It>, class... Never>
constexpr void fill(It first, It last, const T &value,
                    detail::never<Never>...) {
  if constexpr (detail::fills_block<It, T>) {
    detail::fill_block(first, last, static_cast<detail::iter_value<It>>(value));
  } else {
    for (; first != last; ++first) {
      *first = value;
    }
  }
}

/// Gives this many elements the same value, none if the number is negative.
/// Returns the place behind them.
template <class Out, class Count, class T = detail::iter_value<Out>,
          class... Never>
constexpr Out fill_n(Out first, Count count, const T &value,
                     detail::never<Never>...) {
  auto left = +count; // Whatever turns into a number is one from here on.
  if constexpr (detail::level_of<Out> >= detail::level::random_access) {
    const Out last =
        first + static_cast<detail::iter_difference<Out>>(left > 0 ? left : 0);
    headstart::fill(first, last, value);
    return last;
  } else {
    for (; left > 0; --left) {
      *first = value;
      ++first;
    }
    return first;
  }
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

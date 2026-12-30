#ifndef HEADSTART_DETAIL_COPY_HPP
#define HEADSTART_DETAIL_COPY_HPP

#include "blocks.hpp"
#include "contiguous.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Copying and moving ranges.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
/// Copies a block of elements to a place that may overlap with it.
template <class From, class In, class Out>
constexpr void copy_block(In from, iter_difference<In> count, Out to) {
  if (!is_simple<iter_value<In>> && count == 1) {
    // One object alone may be the base of a larger one, and members of that may
    // be in its last bytes.
    *to = static_cast<From>(*from);
  } else if (count > 0) {
    detail::move_elements(__builtin_addressof(*to), __builtin_addressof(*from),
                          static_cast<size_t>(count));
  }
}

/// What std::move makes of an element.
template <class It>
using iter_moved = remove_reference_t<iter_reference<It>> &&;
} // namespace detail

/// Copies a range to another place, from the first element to the last. The new
/// place may begin before the old one and overlap with it.
template <class In, class Out, class... Never>
constexpr Out copy(In first, In last, Out to, detail::never<Never>...) {
  if constexpr (detail::copies_block<In, Out>) {
    if (detail::can_move_elements()) {
      const auto count = last - first;
      detail::copy_block<detail::iter_reference<In>>(first, count, to);
      return to + static_cast<detail::iter_difference<Out>>(count);
    }
  }
  for (; first != last; ++first) {
    *to = *first;
    ++to;
  }
  return to;
}

/// Copies this many elements, none if the number is negative.
template <class In, class Count, class Out, class... Never>
constexpr Out copy_n(In first, Count count, Out to, detail::never<Never>...) {
  auto left = +count; // Whatever turns into a number is one from here on.
  if (!(left > 0)) {
    return to;
  }
  if constexpr (detail::level_of<In> >= detail::level::random_access) {
    const In last = first + static_cast<detail::iter_difference<In>>(left);
    return headstart::copy(first, last, to);
  } else {
    *to = *first;
    // An iterator that reads from outside must not go on to an element that
    // nobody wants.
    for (--left; left > 0; --left) {
      ++first;
      *++to = *first;
    }
    return ++to;
  }
}

/// Copies a range so that it ends at `to`, from the last element to the first.
/// The new place may end behind the old one and overlap with it.
template <class In, class Out, class... Never>
constexpr Out copy_backward(In first, In last, Out to,
                            detail::never<Never>...) {
  if constexpr (detail::copies_block<In, Out>) {
    if (detail::can_move_elements()) {
      const auto count = last - first;
      to -= static_cast<detail::iter_difference<Out>>(count);
      detail::copy_block<detail::iter_reference<In>>(first, count, to);
      return to;
    }
  }
  while (first != last) {
    *--to = *--last;
  }
  return to;
}

/// Moves the values of a range to another place, as copy() copies them.
template <class In, class Out, class... Never>
constexpr Out move(In first, In last, Out to, detail::never<Never>...) {
  if constexpr (detail::copies_block<In, Out, detail::iter_moved<In>>) {
    if (detail::can_move_elements()) {
      const auto count = last - first;
      detail::copy_block<detail::iter_moved<In>>(first, count, to);
      return to + static_cast<detail::iter_difference<Out>>(count);
    }
  }
  for (; first != last; ++first) {
    *to = static_cast<detail::iter_moved<In>>(*first);
    ++to;
  }
  return to;
}

/// Moves the values of a range so that they end at `to`, as copy_backward()
/// copies them.
template <class In, class Out, class... Never>
constexpr Out move_backward(In first, In last, Out to,
                            detail::never<Never>...) {
  if constexpr (detail::copies_block<In, Out, detail::iter_moved<In>>) {
    if (detail::can_move_elements()) {
      const auto count = last - first;
      to -= static_cast<detail::iter_difference<Out>>(count);
      detail::copy_block<detail::iter_moved<In>>(first, count, to);
      return to;
    }
  }
  while (first != last) {
    --last;
    *--to = static_cast<detail::iter_moved<In>>(*last);
  }
  return to;
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

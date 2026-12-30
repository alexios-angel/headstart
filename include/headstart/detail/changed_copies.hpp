#ifndef HEADSTART_DETAIL_CHANGED_COPIES_HPP
#define HEADSTART_DETAIL_CHANGED_COPIES_HPP

#include "copy.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Copies of a range that leave some elements out, change them, or have them in
/// another order.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Copies the elements that pass a test.
template <class In, class Out, class Predicate, class... Never>
constexpr Out copy_if(In first, In last, Out to, Predicate passes,
                      detail::never<Never>...) {
  for (; first != last; ++first) {
    if (detail::truth(passes(*first))) {
      *to = *first;
      ++to;
    }
  }
  return to;
}
/// Copies all elements but those with this value.
template <class In, class Out, class T = detail::iter_value<In>, class... Never>
constexpr Out remove_copy(In first, In last, Out to, const T &value,
                          detail::never<Never>...) {
  for (; first != last; ++first) {
    if (!detail::truth(*first == value)) {
      *to = *first;
      ++to;
    }
  }
  return to;
}
/// Copies the elements that don't pass a test.
template <class In, class Out, class Predicate, class... Never>
constexpr Out remove_copy_if(In first, In last, Out to, Predicate passes,
                             detail::never<Never>...) {
  for (; first != last; ++first) {
    if (!detail::truth(passes(*first))) {
      *to = *first;
      ++to;
    }
  }
  return to;
}

/// Copies a range, with another value for the elements that have this one.
template <class In, class Out, class T = detail::iter_value<Out>,
          class... Never>
constexpr Out replace_copy(In first, In last, Out to, const T &old,
                           const T &value, detail::never<Never>...) {
  for (; first != last; ++first) {
    if (detail::truth(*first == old)) {
      *to = value;
    } else {
      *to = *first;
    }
    ++to;
  }
  return to;
}
/// Copies a range, with the same value for all elements that pass a test.
template <class In, class Out, class Predicate,
          class T = detail::iter_value<Out>, class... Never>
constexpr Out replace_copy_if(In first, In last, Out to, Predicate passes,
                              const T &value, detail::never<Never>...) {
  for (; first != last; ++first) {
    if (detail::truth(passes(*first))) {
      *to = value;
    } else {
      *to = *first;
    }
    ++to;
  }
  return to;
}

/// Copies a range so that its last element comes first.
template <class In, class Out, class... Never>
constexpr Out reverse_copy(In first, In last, Out to, detail::never<Never>...) {
  while (first != last) {
    --last;
    *to = *last;
    ++to;
  }
  return to;
}
/// Copies a range so that `middle` comes first, and what is before it behind
/// the last element.
template <class In, class Out, class... Never>
constexpr Out rotate_copy(In first, In middle, In last, Out to,
                          detail::never<Never>...) {
  return headstart::copy(first, middle, headstart::copy(middle, last, to));
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

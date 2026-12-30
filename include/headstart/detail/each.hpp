#ifndef HEADSTART_DETAIL_EACH_HPP
#define HEADSTART_DETAIL_EACH_HPP

#include "contiguous.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Calling a function for each element: for_each, transform, generate and
/// replace.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Calls a function with each element, from the first to the last. Returns the
/// function, because it may have counted something.
template <class It, class Function, class... Never>
constexpr Function for_each(It first, It last, Function f,
                            detail::never<Never>...) {
  for (; first != last; ++first) {
    f(*first);
  }
  return f;
}
/// The same for this many elements. Returns the place behind the last one.
template <class It, class Count, class Function, class... Never>
constexpr It for_each_n(It first, Count count, Function f,
                        detail::never<Never>...) {
  for (auto left = +count; left > 0; --left) {
    f(*first);
    ++first;
  }
  return first;
}

/// Writes what a function makes of each element to another place, which may be
/// the old one.
template <class In, class Out, class Function, class... Never>
constexpr Out transform(In first, In last, Out to, Function f,
                        detail::never<Never>...) {
  for (; first != last; ++first) {
    *to = f(*first);
    ++to;
  }
  return to;
}
/// The same for a function of two elements, one of each range.
template <class In, class Other, class Out, class Function, class... Never>
constexpr Out transform(In first, In last, Other other, Out to, Function f,
                        detail::never<Never>...) {
  for (; first != last; ++first) {
    *to = f(*first, *other);
    ++other;
    ++to;
  }
  return to;
}

/// Gives each element the next result of a function.
template <class It, class Function, class... Never>
constexpr void generate(It first, It last, Function next,
                        detail::never<Never>...) {
  for (; first != last; ++first) {
    *first = next();
  }
}
/// The same for this many elements, none if the number is negative.
template <class Out, class Count, class Function, class... Never>
constexpr Out generate_n(Out first, Count count, Function next,
                         detail::never<Never>...) {
  for (auto left = +count; left > 0; --left) {
    *first = next();
    ++first;
  }
  return first;
}

/// Gives all elements that have one value another one.
template <class It, class T = detail::iter_value<It>, class... Never>
constexpr void replace(It first, It last, const T &old, const T &value,
                       detail::never<Never>...) {
  for (; first != last; ++first) {
    if (detail::truth(*first == old)) {
      *first = value;
    }
  }
}
/// Gives all elements that pass a test the same value.
template <class It, class Predicate, class T = detail::iter_value<It>,
          class... Never>
constexpr void replace_if(It first, It last, Predicate passes, const T &value,
                          detail::never<Never>...) {
  for (; first != last; ++first) {
    if (detail::truth(passes(*first))) {
      *first = value;
    }
  }
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

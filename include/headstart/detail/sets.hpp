#ifndef HEADSTART_DETAIL_SETS_HPP
#define HEADSTART_DETAIL_SETS_HPP

#include "copy.hpp"
#include "predicates.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Two sorted ranges as sets: what is in both, in one of them, or in only one.
/// An element may be in a set several times.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Whether a sorted range has all elements of another one.
template <class A, class B, class Compare, class... Never>
[[nodiscard]] constexpr bool includes(A a, A a_end, B b, B b_end, Compare less,
                                      detail::never<Never>...) {
  while (b != b_end) {
    if (a == a_end || detail::truth(less(*b, *a))) {
      return false;
    }
    if (!detail::truth(less(*a, *b))) {
      ++b;
    }
    ++a;
  }
  return true;
}
template <class A, class B, class... Never>
[[nodiscard]] constexpr bool includes(A a, A a_end, B b, B b_end,
                                      detail::never<Never>...) {
  return headstart::includes(a, a_end, b, b_end, detail::by_less());
}

/// Copies what is in one of two sorted ranges or in both. An element that is in
/// both comes from the first one.
template <class A, class B, class Out, class Compare, class... Never>
// NOLINTNEXTLINE(readability-function-size): std has as many parameters.
constexpr Out set_union(A a, A a_end, B b, B b_end, Out to, Compare less,
                        detail::never<Never>...) {
  while (a != a_end && b != b_end) {
    // One way out for each answer: a compiler would make a number of the second
    // one if it only decided whether b goes on, and then every step has to wait
    // for it.
    if (detail::truth(less(*a, *b))) {
      *to = *a;
      ++a;
    } else if (detail::truth(less(*b, *a))) {
      *to = *b;
      ++b;
    } else {
      *to = *a;
      ++a;
      ++b;
    }
    ++to;
  }
  return headstart::copy(b, b_end, headstart::copy(a, a_end, to));
}
/// The same for ranges that are sorted by <.
template <class A, class B, class Out, class... Never>
constexpr Out set_union(A a, A a_end, B b, B b_end, Out to,
                        detail::never<Never>...) {
  return headstart::set_union(a, a_end, b, b_end, to, detail::by_less());
}

/// Copies from the first of two sorted ranges what is in both.
template <class A, class B, class Out, class Compare, class... Never>
// NOLINTNEXTLINE(readability-function-size): std has as many parameters.
constexpr Out set_intersection(A a, A a_end, B b, B b_end, Out to, Compare less,
                               detail::never<Never>...) {
  while (a != a_end && b != b_end) {
    if (detail::truth(less(*a, *b))) {
      ++a;
      continue;
    }
    if (!detail::truth(less(*b, *a))) {
      *to = *a;
      ++to;
      ++a;
    }
    ++b;
  }
  return to;
}
template <class A, class B, class Out, class... Never>
constexpr Out set_intersection(A a, A a_end, B b, B b_end, Out to,
                               detail::never<Never>...) {
  return headstart::set_intersection(a, a_end, b, b_end, to, detail::by_less());
}

/// Copies what is in the first of two sorted ranges, but not in the second.
template <class A, class B, class Out, class Compare, class... Never>
// NOLINTNEXTLINE(readability-function-size): std has as many parameters.
constexpr Out set_difference(A a, A a_end, B b, B b_end, Out to, Compare less,
                             detail::never<Never>...) {
  while (a != a_end && b != b_end) {
    if (detail::truth(less(*a, *b))) {
      *to = *a;
      ++to;
      ++a;
      continue;
    }
    if (!detail::truth(less(*b, *a))) {
      ++a;
    }
    ++b;
  }
  return headstart::copy(a, a_end, to);
}
template <class A, class B, class Out, class... Never>
constexpr Out set_difference(A a, A a_end, B b, B b_end, Out to,
                             detail::never<Never>...) {
  return headstart::set_difference(a, a_end, b, b_end, to, detail::by_less());
}

/// Copies what is in only one of two sorted ranges.
template <class A, class B, class Out, class Compare, class... Never>
// NOLINTNEXTLINE(readability-function-size): std has as many parameters.
constexpr Out set_symmetric_difference(A a, A a_end, B b, B b_end, Out to,
                                       Compare less, detail::never<Never>...) {
  while (a != a_end && b != b_end) {
    if (detail::truth(less(*a, *b))) {
      *to = *a;
      ++to;
      ++a;
      continue;
    }
    if (detail::truth(less(*b, *a))) {
      *to = *b;
      ++to;
    } else {
      ++a;
    }
    ++b;
  }
  return headstart::copy(b, b_end, headstart::copy(a, a_end, to));
}
template <class A, class B, class Out, class... Never>
constexpr Out set_symmetric_difference(A a, A a_end, B b, B b_end, Out to,
                                       detail::never<Never>...) {
  return headstart::set_symmetric_difference(a, a_end, b, b_end, to,
                                             detail::by_less());
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

#ifndef HEADSTART_DETAIL_RANGE_CALLS_HPP
#define HEADSTART_DETAIL_RANGE_CALLS_HPP

#include "identity.hpp"
#include "invoke.hpp"
#include "predicates.hpp"
#include "range_operations.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// A function and its projections as one function. The algorithms for ranges
/// get them one by one, and those that do the work want only one.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {
namespace detail_algorithms {

/// A test that sees what a projection makes of an element, or of two. With two
/// projections each argument has its own. It only refers to all of them, since
/// nobody expects an algorithm to copy a function.
///
/// The answer is a bool, because what the test itself gives may point into what
/// the projection gave, and that is gone at the end of the call.
template <class F, class ByA, class ByB = ByA> struct composed {
  F &f;
  ByA &by_a;
  ByB &by_b;

  template <class T> constexpr bool operator()(T &&x) const {
    return detail::truth(
        detail::invoke(f, detail::invoke(by_a, static_cast<T &&>(x))));
  }
  template <class T, class U> constexpr bool operator()(T &&a, U &&b) const {
    return detail::truth(
        detail::invoke(f, detail::invoke(by_a, static_cast<T &&>(a)),
                       detail::invoke(by_b, static_cast<U &&>(b))));
  }
};

/// Makes one test of a function and its projections. If it only compares the
/// elements themselves, it is one that the classic algorithms know, and some of
/// them have a shorter way then.
template <class F, class ByA, class ByB>
constexpr auto compose(F &f, ByA &by_a, ByB &by_b) {
  constexpr bool is_direct =
      is_same_v<ByA, identity> && is_same_v<ByB, identity>;
  if constexpr (is_direct && is_same_v<F, ranges::less>) {
    return detail::by_less();
  } else if constexpr (is_direct && is_same_v<F, ranges::equal_to>) {
    return detail::by_equality();
  } else {
    return composed<F, ByA, ByB>{f, by_a, by_b};
  }
}
template <class F, class By> constexpr auto compose(F &f, By &by) {
  return detail_algorithms::compose(f, by, by);
}

/// Whether what a projection makes of an element is equal to a value.
template <class T, class By> struct equals {
  const T &value;
  By &by;

  template <class U> constexpr bool operator()(U &&x) const {
    if constexpr (is_same_v<By, identity>) { // fewer steps in a constant
      return detail::truth(static_cast<U &&>(x) == value);
    } else {
      return detail::truth(detail::invoke(by, static_cast<U &&>(x)) == value);
    }
  }
};

} // namespace detail_algorithms
} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

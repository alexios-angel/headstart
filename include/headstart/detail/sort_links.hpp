#ifndef HEADSTART_DETAIL_SORT_LINKS_HPP
#define HEADSTART_DETAIL_SORT_LINKS_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Sorts nodes without a move of their elements. A chain is nodes that know the
/// next one, and behind the last one comes `end`.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Goes on in a chain while a test holds, and gives the last node before `at`.
template <class Links, class Test>
constexpr Links *skip_run(Links *&at, const Links *end, const Test &goes_on) {
  Links *last = at;
  do {
    last = at;
    at = at->after;
  } while (at != end && goes_on());
  return last;
}

/// Makes one sorted chain of two, and gives its first node. Of equal elements,
/// those of `a` come first. Nodes of one chain that also follow each other in
/// the new one keep their link, so what is sorted already costs no writing.
template <class Links, class Less>
constexpr Links *merge_chains(Links *a, Links *b, const Links *end,
                              const Less &less) {
  const auto b_is_next = [&] { return less(b, a); };
  const auto a_is_next = [&] { return !less(b, a); };
  Links *first = a;
  if (b_is_next()) {
    first = b;
    detail::skip_run(b, end, b_is_next)->after = a;
  }
  while (b != end) {
    detail::skip_run(a, end, a_is_next)->after = b;
    if (a == end) {
      break;
    }
    detail::skip_run(b, end, b_is_next)->after = a;
  }
  return first;
}

/// Takes this many nodes off a chain, at least one, and gives the first one of
/// a sorted chain of them.
template <class Links, class Less>
// NOLINTNEXTLINE(misc-no-recursion): it halves the count each time.
constexpr Links *take_sorted(Links *&rest, size_t count, Links *end,
                             const Less &less) {
  if (count == 1) {
    Links *const only = rest;
    rest = only->after;
    only->after = end;
    return only;
  }
  const size_t half = count / 2;
  Links *const a = detail::take_sorted(rest, half, end, less);
  Links *const b = detail::take_sorted(rest, count - half, end, less);
  return detail::merge_chains(a, b, end, less);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

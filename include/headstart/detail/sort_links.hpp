#ifndef HEADSTART_DETAIL_SORT_LINKS_HPP
#define HEADSTART_DETAIL_SORT_LINKS_HPP

#include "core.hpp"
#include "unforeseen.hpp"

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

/// The rest of two sorted parts of a list, while they become one:
///
///     at -> a ... middle -> b ... -> what follows
///
/// `at` is the last node that has its place already. The list is whole again
/// when this goes, however far the work is.
template <class Links> struct two_chains {
  Links *at;
  Links *a;
  Links *middle;
  Links *b;
  HEADSTART_CONSTEXPR20 ~two_chains() {
    at->after = a;
    middle->after = b;
  }
};
/// Makes one sorted part of the two behind `before`, the first of which ends
/// with `middle` and the second with `last`. Gives the last node of it. Of
/// equal elements, those of the first part come first.
template <class Links, class Less>
HEADSTART_CONSTEXPR20 Links *merge_behind(Links *before, Links *middle,
                                          Links *last, const Less &less) {
  Links *const second = middle->after;
  Links *const end = last->after;
  two_chains<Links> rest{before, before->after, middle, second};
  while (rest.a != second && rest.b != end) {
    // Nobody can foresee which one is next, so there is no branch. Both that
    // may follow are loaded early, so that no step waits for another one.
    Links *const after_a = detail::load_now(rest.a->after);
    Links *const after_b = detail::load_now(rest.b->after);
    const bool takes_b = less(rest.b, rest.a);
    Links *const next = detail::unforeseen(takes_b, rest.b, rest.a);
    rest.at->after = next;
    rest.at = next;
    rest.a = detail::unforeseen(takes_b, rest.a, after_a);
    rest.b = detail::unforeseen(takes_b, after_b, rest.b);
  }
  return rest.b == end ? middle : last;
}
/// Sorts this many nodes behind `before`, at least one, and gives the last one.
template <class Links, class Less>
// NOLINTNEXTLINE(misc-no-recursion): it halves the count each time.
HEADSTART_CONSTEXPR20 Links *sort_behind(Links *before, size_t count,
                                         const Less &less) {
  if (count == 1) {
    return before->after;
  }
  Links *const middle = detail::sort_behind(before, count / 2, less);
  Links *const last = detail::sort_behind(middle, count - (count / 2), less);
  // Much of what is sorted is in order already, or runs backwards. Few nodes
  // can do so by chance, and then a guess would often be wrong.
  if (count > 8) {
    Links *const second = middle->after;
    if (!less(second, middle)) {
      return last;
    }
    if (less(last, before->after)) {
      middle->after = last->after;
      last->after = before->after;
      before->after = second;
      return middle;
    }
  }
  return detail::merge_behind(before, middle, last, less);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

#ifndef HEADSTART_DETAIL_PERMUTATIONS_HPP
#define HEADSTART_DETAIL_PERMUTATIONS_HPP

#include "advance.hpp"
#include "equal.hpp"
#include "predicates.hpp"
#include "rotate.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The orders that the elements of a range can have: the next one, the one
/// before, and whether two ranges differ in nothing else.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
/// Goes on to the next order, in which rises(a, b) says that the element at b
/// belongs behind the one at a. After the last order comes the first one, and
/// the answer is false.
template <class It, class Test>
constexpr bool permute(It first, It last, Test rises) {
  if (first == last) {
    return false;
  }
  It at = last;
  --at;
  It behind = at;
  do {
    if (at == first) {
      headstart::reverse(first, last);
      return false;
    }
    behind = at;
    --at;
  } while (!rises(at, behind));
  // All behind `at` go down. The last one of them that is still greater takes
  // its place, and the rest begins again from the smallest.
  It next = last;
  do {
    --next;
  } while (!rises(at, next));
  detail::swap_places(at, next);
  headstart::reverse(behind, last);
  return true;
}
} // namespace detail

/// Puts the elements into the next order, as words are in a dictionary. After
/// the last order comes the first one again, and the answer is false.
template <class It, class Compare, class... Never>
constexpr bool next_permutation(It first, It last, Compare less,
                                detail::never<Never>...) {
  return detail::permute(first, last, [&](const It &a, const It &b) {
    return detail::truth(less(*a, *b));
  });
}
template <class It, class... Never>
constexpr bool next_permutation(It first, It last, detail::never<Never>...) {
  return headstart::next_permutation(first, last, detail::by_less());
}
/// Puts the elements into the order before. Before the first one comes the last
/// one again, and the answer is false.
template <class It, class Compare, class... Never>
constexpr bool prev_permutation(It first, It last, Compare less,
                                detail::never<Never>...) {
  return detail::permute(first, last, [&](const It &a, const It &b) {
    return detail::truth(less(*b, *a));
  });
}
template <class It, class... Never>
constexpr bool prev_permutation(It first, It last, detail::never<Never>...) {
  return headstart::prev_permutation(first, last, detail::by_less());
}

namespace detail {
/// How many elements are the same as the one behind an iterator.
template <class It, class Other, class End, class Same>
constexpr iter_difference<It> count_like(const It &wanted, Other first,
                                         const End &last, Same &same) {
  iter_difference<It> found = 0;
  for (; first != last; ++first) {
    if (detail::truth(same(*wanted, *first))) {
      ++found;
    }
  }
  return found;
}
/// Whether each element comes as often in one range as in another one of the
/// same length. One test is for two elements of the first range, and the other
/// one for an element of each.
template <class It, class End, class Other, class OtherEnd, class Same,
          class SameThere>
constexpr bool is_shuffled(It first, const End &last, Other other,
                           const OtherEnd &other_end, Same &same,
                           SameThere &same_there) {
  for (It it = first; it != last; ++it) {
    It before = first;
    while (before != it && !detail::truth(same(*before, *it))) {
      ++before;
    }
    if (before != it) {
      continue; // It was counted when it came for the first time.
    }
    const auto wanted = detail::count_like(it, other, other_end, same_there);
    if (wanted == 0 || detail::count_like(it, it, last, same) != wanted) {
      return false;
    }
  }
  return true;
}
} // namespace detail
/// Whether two ranges have the same elements, in any order. The second one is
/// as long as the first if nothing says where it ends.
template <class It, class Other, class Same, class... Never>
[[nodiscard]] constexpr bool is_permutation(It first, It last, Other other,
                                            Same same,
                                            detail::never<Never>...) {
  while (first != last && detail::truth(same(*first, *other))) {
    ++first;
    ++other;
  }
  if (first == last) {
    return true;
  }
  Other other_end = other;
  headstart::advance(other_end, headstart::distance(first, last));
  return detail::is_shuffled(first, last, other, other_end, same, same);
}
template <class It, class Other, class... Never>
[[nodiscard]] constexpr bool is_permutation(It first, It last, Other other,
                                            detail::never<Never>...) {
  return headstart::is_permutation(first, last, other, detail::by_equality());
}
template <class It, class Other, class Same, class... Never>
[[nodiscard]] constexpr bool is_permutation(It first, It last, Other other,
                                            Other other_end, Same same,
                                            detail::never<Never>...) {
  if constexpr (detail::are_measured<It, Other>) {
    if (last - first != other_end - other) {
      return false;
    }
  }
  while (first != last && other != other_end &&
         detail::truth(same(*first, *other))) {
    ++first;
    ++other;
  }
  if (first == last || other == other_end) {
    return first == last && other == other_end;
  }
  if constexpr (!detail::are_measured<It, Other>) {
    if (headstart::distance(first, last) !=
        headstart::distance(other, other_end)) {
      return false;
    }
  }
  return detail::is_shuffled(first, last, other, other_end, same, same);
}
template <class It, class Other, class... Never>
[[nodiscard]] constexpr bool is_permutation(It first, It last, Other other,
                                            Other other_end,
                                            detail::never<Never>...) {
  return headstart::is_permutation(first, last, other, other_end,
                                   detail::by_equality());
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

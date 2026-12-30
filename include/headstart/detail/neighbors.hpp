#ifndef HEADSTART_DETAIL_NEIGHBORS_HPP
#define HEADSTART_DETAIL_NEIGHBORS_HPP

#include "contiguous.hpp"
#include "predicates.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What an element and the next one have to do with each other: whether they
/// are the same, and whether they are in order.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
/// The first element for which a test of it and the next one holds, or the end.
/// The test gets iterators. The end may be of another type than those.
template <class It, class S, class Test>
constexpr It find_pair(It first, const S &last, Test test) {
  if (first == last) {
    return first;
  }
  It next = first;
  for (++next; next != last; ++next) {
    if (test(first, next)) {
      return first;
    }
    first = next;
  }
  if constexpr (is_same_v<It, S>) {
    return last; // GCC sees at once what this is equal to.
  } else {
    return next;
  }
}
/// The last element before the first one that is less than the one before it,
/// or the end if there is none.
template <class It, class S, class Compare>
constexpr It last_in_order(It first, const S &last, Compare &less) {
  return detail::find_pair(first, last, [&less](const It &a, const It &b) {
    return detail::truth(less(*b, *a));
  });
}
/// Whether no element is less than the one before it.
template <class It, class S, class Compare>
constexpr bool is_in_order(It first, const S &last, Compare &less) {
  return detail::last_in_order(first, last, less) == last;
}
} // namespace detail

/// The first element that is the same as the next one, or the end. Another test
/// may say what the same is.
template <class It, class Same, class... Never>
[[nodiscard]] constexpr It adjacent_find(It first, It last, Same same,
                                         detail::never<Never>...) {
  return detail::find_pair(first, last, [&same](const It &a, const It &b) {
    return detail::truth(same(*a, *b));
  });
}
template <class It, class... Never>
[[nodiscard]] constexpr It adjacent_find(It first, It last,
                                         detail::never<Never>...) {
  return headstart::adjacent_find(first, last, detail::by_equality());
}

/// The first element that is less than the one before it, or the end. All
/// before it are in order.
template <class It, class Compare, class... Never>
[[nodiscard]] constexpr It is_sorted_until(It first, It last, Compare less,
                                           detail::never<Never>...) {
  It it = detail::last_in_order(first, last, less);
  return it == last ? last : ++it;
}
template <class It, class... Never>
[[nodiscard]] constexpr It is_sorted_until(It first, It last,
                                           detail::never<Never>...) {
  return headstart::is_sorted_until(first, last, detail::by_less());
}
/// Whether no element is less than the one before it.
template <class It, class Compare, class... Never>
[[nodiscard]] constexpr bool is_sorted(It first, It last, Compare less,
                                       detail::never<Never>...) {
  return detail::is_in_order(first, last, less);
}
template <class It, class... Never>
[[nodiscard]] constexpr bool is_sorted(It first, It last,
                                       detail::never<Never>...) {
  return headstart::is_sorted(first, last, detail::by_less());
}

/// Leaves only the first of several elements in a row that are the same.
/// Returns the end of what is left. The container is as long as before.
template <class It, class Same, class... Never>
[[nodiscard]] constexpr It unique(It first, It last, Same same,
                                  detail::never<Never>...) {
  first = detail::find_pair(first, last, [&same](const It &a, const It &b) {
    return detail::truth(same(*a, *b));
  });
  if (first == last) {
    return last;
  }
  It next = first;
  ++next; // It is the same, as somebody has asked already.
  for (++next; next != last; ++next) {
    if (!detail::truth(same(*first, *next))) {
      ++first;
      *first = static_cast<detail::iter_moved<It>>(*next);
    }
  }
  return ++first;
}
template <class It, class... Never>
[[nodiscard]] constexpr It unique(It first, It last, detail::never<Never>...) {
  return headstart::unique(first, last, detail::by_equality());
}

namespace detail {
/// Copies each element that isn't the same as the last one that was copied. An
/// iterator remembers which one that was. The range has at least one element,
/// and both iterators go on to the end.
template <class In, class S, class Out, class Same>
constexpr void copy_changes(In &first, const S &last, Out &to, Same &same) {
  In kept = first;
  *to = *first;
  while (++first != last) {
    if (!detail::truth(same(*kept, *first))) {
      kept = first;
      *++to = *first;
    }
  }
  ++to;
}
/// The same if elements can be read only once, but their copies again.
template <class In, class S, class Out, class Same>
constexpr void copy_changes_back(In &first, const S &last, Out &to,
                                 Same &same) {
  *to = *first;
  while (++first != last) {
    if (!detail::truth(same(*to, *first))) {
      *++to = *first;
    }
  }
  ++to;
}
/// The same if neither can be read again. Then a third copy is kept.
template <class T, class In, class S, class Out, class Same>
constexpr void copy_changes_once(In &first, const S &last, Out &to,
                                 Same &same) {
  T kept(*first);
  *to = kept;
  while (++first != last) {
    if (!detail::truth(same(kept, *first))) {
      kept = *first;
      *++to = kept;
    }
  }
  ++to;
}
} // namespace detail
/// Copies a range, but only the first of several elements in a row that are the
/// same.
template <class In, class Out, class Same, class... Never>
constexpr Out unique_copy(In first, In last, Out to, Same same,
                          detail::never<Never>...) {
  using detail::level;
  if (first == last) {
    return to;
  }
  if constexpr (detail::level_of<In> >= level::forward) {
    detail::copy_changes(first, last, to, same);
  } else if constexpr (detail::level_of<Out> >= level::forward &&
                       is_same_v<detail::iter_value<In>,
                                 detail::iter_value<Out>>) {
    detail::copy_changes_back(first, last, to, same);
  } else {
    detail::copy_changes_once<detail::iter_value<In>>(first, last, to, same);
  }
  return to;
}
template <class In, class Out, class... Never>
constexpr Out unique_copy(In first, In last, Out to, detail::never<Never>...) {
  return headstart::unique_copy(first, last, to, detail::by_equality());
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

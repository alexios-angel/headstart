#ifndef HEADSTART_DETAIL_EQUAL_HPP
#define HEADSTART_DETAIL_EQUAL_HPP

#include "bits.hpp"
#include "blocks.hpp"
#include "contiguous.hpp"
#include "predicates.hpp"
#include "relations.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Comparing two ranges.

namespace headstart {
inline namespace HEADSTART_ABI {

// Only its name is needed here, and it costs more than the rest of this file.
// <algorithm> has all of it.
template <class First, class Second> struct pair;

namespace detail {
/// How many bytes at the beginning of two short blocks are the same. This and
/// the next one are templates only because GCC reads a loop in half the time
/// then.
template <int = 0>
size_t count_same_few(const unsigned char *left, const unsigned char *right,
                      size_t count) noexcept {
  size_t same = 0;
  for (; count - same >= sizeof(uint64); same += sizeof(uint64)) {
    uint64 x = 0;
    uint64 y = 0;
    detail::copy_bytes(&x, left + same, sizeof x);
    detail::copy_bytes(&y, right + same, sizeof y);
    if (x != y) {
      const int bits = HEADSTART_BIG_ENDIAN ? detail::leading_zeros(x ^ y)
                                            : detail::trailing_zeros(x ^ y);
      return same + static_cast<size_t>(bits / 8);
    }
  }
  while (same != count && left[same] == right[same]) {
    ++same;
  }
  return same;
}
/// The same for blocks of any length. memcmp() is quicker than any loop, but it
/// only says that two blocks differ, and not where. So the blocks that it gets
/// are small at first and never large.
template <int = 0>
size_t count_same_bytes(const void *a, const void *b, size_t count) noexcept {
  const auto *const left = static_cast<const unsigned char *>(a);
  const auto *const right = static_cast<const unsigned char *>(b);
  size_t step = 32;
  size_t same =
      detail::count_same_few(left, right, count < step ? count : step);
  if (same < step) {
    return same;
  }
  while (count - same >= step &&
         detail::compare_bytes(left + same, right + same, step) == 0) {
    same += step;
    step = step < 512 ? 2 * step : step;
  }
  return same + detail::count_same_few(left + same, right + same, count - same);
}
/// How many elements at the beginning of two blocks are the same.
template <class A, class B>
iter_difference<A> count_same(A first, B other, iter_difference<A> count) {
  using value = iter_value<A>;
  if (count == 0) {
    return 0;
  }
  return static_cast<iter_difference<A>>(
      detail::count_same_bytes(__builtin_addressof(*first),
                               __builtin_addressof(*other),
                               detail::bytes_of<value>(count)) /
      sizeof(value));
}

/// Whether both ranges know how long they are without a walk.
template <class A, class B>
inline constexpr bool are_measured =
    level_of<A> >= level::random_access && level_of<B> >= level::random_access;

/// How many elements the shorter one of two ranges has. The other one gets as
/// many as its iterator counts with.
template <class A, class B>
constexpr iter_difference<A> shorter(A first, A last, B other, B other_last) {
  const auto count = last - first;
  const auto other_count = other_last - other;
  return detail::as_length(other_count) < detail::as_length(count)
             ? static_cast<iter_difference<A>>(other_count)
             : count;
}

/// Whether the first one of two blocks comes before the other one in a
/// dictionary.
template <class A, class B>
bool comes_first(A first, A last, B other, B other_last) {
  using value = iter_value<A>;
  const auto count = detail::shorter(first, last, other, other_last);
  const bool is_shorter = last - first < other_last - other;
  if constexpr (is_integer<value> && sizeof(value) == 1 && !has_sign<value>) {
    // Bytes in memory have the order of these numbers.
    const int order = count == 0
                          ? 0
                          : detail::compare_bytes(__builtin_addressof(*first),
                                                  __builtin_addressof(*other),
                                                  static_cast<size_t>(count));
    return order == 0 ? is_shorter : order < 0;
  } else {
    const auto same = detail::count_same(first, other, count);
    return same == count
               ? is_shorter
               : first[same] < other[static_cast<iter_difference<B>>(same)];
  }
}
} // namespace detail

/// The first place where two ranges differ, as a pair of iterators. The second
/// range has to be as long as the first, if its end isn't named.
template <class A, class B, class Predicate, class... Never>
[[nodiscard]] constexpr pair<A, B>
mismatch(A first, A last, B other, Predicate same, detail::never<Never>...) {
  while (first != last && detail::truth(same(*first, *other))) {
    ++first;
    ++other;
  }
  return pair<A, B>(first, other);
}
template <class A, class B, class... Never>
[[nodiscard]] constexpr pair<A, B> mismatch(A first, A last, B other,
                                            detail::never<Never>...) {
  if constexpr (detail::compares_block<A, B>) {
    if (!__builtin_is_constant_evaluated()) {
      const auto same = detail::count_same(first, other, last - first);
      return pair<A, B>(first + same,
                        other + static_cast<detail::iter_difference<B>>(same));
    }
  }
  return headstart::mismatch(first, last, other, detail::by_equality());
}
template <class A, class B, class Predicate, class... Never>
[[nodiscard]] constexpr pair<A, B> mismatch(A first, A last, B other,
                                            B other_last, Predicate same,
                                            detail::never<Never>...) {
  while (first != last && other != other_last &&
         detail::truth(same(*first, *other))) {
    ++first;
    ++other;
  }
  return pair<A, B>(first, other);
}
template <class A, class B, class... Never>
[[nodiscard]] constexpr pair<A, B>
mismatch(A first, A last, B other, B other_last, detail::never<Never>...) {
  if constexpr (detail::are_measured<A, B>) {
    const auto count = detail::shorter(first, last, other, other_last);
    return headstart::mismatch(first, first + count, other);
  } else {
    return headstart::mismatch(first, last, other, other_last,
                               detail::by_equality());
  }
}

/// Whether two ranges have the same elements. The second one has to be as long
/// as the first, if its end isn't named.
template <class A, class B, class Predicate, class... Never>
[[nodiscard]] constexpr bool equal(A first, A last, B other, Predicate same,
                                   detail::never<Never>...) {
  for (; first != last; ++first) {
    if (!detail::truth(same(*first, *other))) {
      return false;
    }
    ++other;
  }
  return true;
}
template <class A, class B, class... Never>
[[nodiscard]] constexpr bool equal(A first, A last, B other,
                                   detail::never<Never>...) {
  if constexpr (detail::compares_block<A, B>) {
    if (!__builtin_is_constant_evaluated()) {
      using value = detail::iter_value<A>;
      return first == last ||
             detail::compare_bytes(__builtin_addressof(*first),
                                   __builtin_addressof(*other),
                                   detail::bytes_of<value>(last - first)) == 0;
    }
  }
  for (; first != last; ++first) {
    if (!detail::truth(*first == *other)) {
      return false;
    }
    ++other;
  }
  return true;
}
template <class A, class B, class Predicate, class... Never>
[[nodiscard]] constexpr bool equal(A first, A last, B other, B other_last,
                                   Predicate same, detail::never<Never>...) {
  if constexpr (detail::are_measured<A, B>) {
    if (last - first != other_last - other) {
      return false;
    }
  }
  for (; first != last && other != other_last; ++first) {
    if (!detail::truth(same(*first, *other))) {
      return false;
    }
    ++other;
  }
  return first == last && other == other_last;
}
template <class A, class B, class... Never>
[[nodiscard]] constexpr bool equal(A first, A last, B other, B other_last,
                                   detail::never<Never>...) {
  if constexpr (detail::are_measured<A, B>) {
    return last - first == other_last - other &&
           headstart::equal(first, last, other);
  } else {
    return headstart::equal(first, last, other, other_last,
                            detail::by_equality());
  }
}

/// Whether the first range comes before the second one in a dictionary: at the
/// first difference it has the smaller element, or it ends there.
template <class A, class B, class Compare, class... Never>
[[nodiscard]] constexpr bool lexicographical_compare(A first, A last, B other,
                                                     B other_last, Compare less,
                                                     detail::never<Never>...) {
  for (; first != last && other != other_last; ++first) {
    if (detail::truth(less(*first, *other))) {
      return true;
    }
    if (detail::truth(less(*other, *first))) {
      return false;
    }
    ++other;
  }
  return first == last && other != other_last;
}
template <class A, class B, class... Never>
[[nodiscard]] constexpr bool lexicographical_compare(A first, A last, B other,
                                                     B other_last,
                                                     detail::never<Never>...) {
  if constexpr (detail::compares_block<A, B> &&
                detail::is_whole<detail::block_value<A>>) {
    if (!__builtin_is_constant_evaluated()) {
      return detail::comes_first(first, last, other, other_last);
    }
  }
  return headstart::lexicographical_compare(first, last, other, other_last,
                                            detail::by_less());
}

#if HEADSTART_CONCEPTS && HEADSTART_SPACESHIP
/// How two ranges are ordered in a dictionary: as their first elements that
/// differ, and by their lengths if there are none.
template <class A, class B, class Compare, class... Never>
[[nodiscard]] constexpr auto
lexicographical_compare_three_way(A first, A last, B other, B other_last,
                                  Compare compare, detail::never<Never>...)
    -> decltype(compare(*first, *other)) {
  using order = typename detail::later<std::strong_ordering, A, B>::type;
  static_assert(
      is_convertible_v<decltype(compare(*first, *other)),
                       typename detail::later<std::partial_ordering, A>::type>,
      "headstart::lexicographical_compare_three_way: the function that "
      "compares must give one of the orderings of <compare>");
  for (; first != last && other != other_last; ++first) {
    if (const auto found = compare(*first, *other); found != 0) {
      return found;
    }
    ++other;
  }
  return first != last         ? order::greater
         : other != other_last ? order::less
                               : order::equal;
}
template <class A, class B, class... Never>
[[nodiscard]] constexpr auto
lexicographical_compare_three_way(A first, A last, B other, B other_last,
                                  detail::never<Never>...)
    -> decltype(*first <=> *other) {
  return headstart::lexicographical_compare_three_way(
      first, last, other, other_last,
      [](const auto &a, const auto &b) { return a <=> b; });
}
#endif

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

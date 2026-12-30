#ifndef HEADSTART_DETAIL_PARTITION_HPP
#define HEADSTART_DETAIL_PARTITION_HPP

#include "bounds.hpp"
#include "copy.hpp"
#include "light.hpp"
#include "rotate.hpp"
#include "scratch.hpp"
#include "uninitialized.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Splitting a range into the elements that pass a test and the others.

namespace headstart {
inline namespace HEADSTART_ABI {

// Only its name is needed here. <algorithm> has all of it.
template <class First, class Second> struct pair;

namespace detail {
/// Goes on to the next element that doesn't pass a test, or to the end.
template <class It, class Predicate>
constexpr void skip_passing(It &first, const It &last, Predicate &passes) {
  while (first != last && detail::truth(passes(*first))) {
    ++first;
  }
}
} // namespace detail

/// Whether all elements that pass a test come before the others.
template <class It, class Predicate, class... Never>
[[nodiscard]] constexpr bool is_partitioned(It first, It last, Predicate passes,
                                            detail::never<Never>...) {
  detail::skip_passing(first, last, passes);
  if (first == last) {
    return true;
  }
  while (++first != last) {
    if (detail::truth(passes(*first))) {
      return false;
    }
  }
  return true;
}
/// The first element of such a range that doesn't pass, or the end. Each
/// question halves what is left.
template <class It, class Predicate, class... Never>
[[nodiscard]] constexpr It partition_point(It first, It last, Predicate passes,
                                           detail::never<Never>...) {
  return detail::find_border(
      first, headstart::distance(first, last),
      [&passes](const It &it) { return detail::truth(passes(*it)); });
}

namespace detail {
/// Exchanges elements that don't pass at the front for others that do.
template <class It, class Predicate>
constexpr It split_by_swaps(It first, It last, Predicate &passes) {
  detail::skip_passing(first, last, passes);
  if (first == last) {
    return first;
  }
  for (It next = first; ++next != last;) {
    if (detail::truth(passes(*next))) {
      detail::swap_places(first, next);
      ++first;
    }
  }
  return first;
}
/// The same with half as many exchanges, because it goes from both ends.
template <class It, class Predicate>
constexpr It split_from_ends(It first, It last, Predicate &passes) {
  detail::skip_passing(first, last, passes);
  while (first != last) {
    // The first element doesn't pass, so the last one that does takes its
    // place.
    --last;
    if (first != last && detail::truth(passes(*last))) {
      detail::swap_places(first, last);
      detail::skip_passing(++first, last, passes);
    }
  }
  return first;
}
/// The same without a jump that depends on the elements. There is at least one.
template <class It, class Predicate>
constexpr It split_light(It first, It last, Predicate &passes) {
  auto *const begin = __builtin_addressof(*first);
  const auto *const border = detail::split(
      begin, begin + (last - first),
      [&passes](const iter_value<It> &x) { return detail::truth(passes(x)); });
  return first + static_cast<iter_difference<It>>(border - begin);
}
} // namespace detail
/// Moves the elements that pass a test before the others. Returns where the
/// others begin. No side keeps its order.
template <class It, class Predicate, class... Never>
constexpr It partition(It first, It last, Predicate passes,
                       detail::never<Never>...) {
  if constexpr (detail::is_light<It>) {
    if (!__builtin_is_constant_evaluated() && first != last) {
      return detail::split_light(first, last, passes);
    }
  }
  if constexpr (detail::level_of<It> >= detail::level::bidirectional) {
    return detail::split_from_ends(first, last, passes);
  } else {
    return detail::split_by_swaps(first, last, passes);
  }
}
/// Copies the elements that pass a test to one place, and the others to another
/// one. Returns both ends.
template <class In, class Out, class Other, class Predicate, class... Never>
constexpr pair<Out, Other> partition_copy(In first, In last, Out to, Other rest,
                                          Predicate passes,
                                          detail::never<Never>...) {
  for (; first != last; ++first) {
    if (detail::truth(passes(*first))) {
      *to = *first;
      ++to;
    } else {
      *rest = *first;
      ++rest;
    }
  }
  return pair<Out, Other>(to, rest);
}

namespace detail {
/// Splits a range while those that don't pass wait in a place with room for
/// all. The first element is one of them.
template <class It, class Predicate>
HEADSTART_CONSTEXPR20 It split_aside(It first, It last, iter_value<It> *place,
                                     Predicate &passes) {
  using value = iter_value<It>;
  value *end = place;
  const row_guard<value *> guard{place, end};
  detail::make(end, static_cast<iter_moved<It>>(*first));
  ++end;
  It to = first;
  while (++first != last) {
    if (detail::truth(passes(*first))) {
      *to = static_cast<iter_moved<It>>(*first);
      ++to;
    } else {
      detail::make(end, static_cast<iter_moved<It>>(*first));
      ++end;
    }
  }
  headstart::move(place, end, to);
  return to;
}
/// Splits a range so that both sides keep their order. The first element is
/// known not to pass. If there isn't room for all, both halves are split, and
/// their inner parts change places.
template <class It, class Predicate>
constexpr It split_stably(It first, It last, iter_difference<It> count,
                          room_for<iter_value<It>> room, Predicate &passes) {
  using difference = iter_difference<It>;
  if (count < 2) {
    return first;
  }
  if (static_cast<size_t>(count) <= room.count) {
    return detail::split_aside(first, last, room.first, passes);
  }
  const auto half = static_cast<difference>(count / 2);
  It middle = first;
  headstart::advance(middle, half);
  const It left = detail::split_stably(first, middle, half, room, passes);
  It right = middle;
  auto rest = static_cast<difference>(count - half);
  while (right != last && detail::truth(passes(*right))) {
    ++right;
    --rest;
  }
  if (right != last) {
    right = detail::split_stably(right, last, rest, room, passes);
  }
  return headstart::rotate(left, middle, right);
}
/// Splits it with memory for all elements, if there is enough.
template <class It, class Predicate>
HEADSTART_CONSTEXPR20 It split_with_memory(It first, It last,
                                           iter_difference<It> count,
                                           Predicate &passes) {
  const scratch<iter_value<It>> memory(static_cast<size_t>(count));
  return detail::split_stably(first, last, count, memory.room(), passes);
}
} // namespace detail
/// Moves the elements that pass a test before the others, and both keep their
/// order. Returns where the others begin.
template <class It, class Predicate, class... Never>
constexpr It stable_partition(It first, It last, Predicate passes,
                              detail::never<Never>...) {
  detail::skip_passing(first, last, passes);
  if (first == last) {
    return first;
  }
  const auto count = headstart::distance(first, last);
  if (detail::lacks_memory<detail::iter_value<It>>()) {
    return detail::split_stably(first, last, count, {nullptr, 0}, passes);
  }
  return detail::split_with_memory(first, last, count, passes);
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

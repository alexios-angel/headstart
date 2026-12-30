#ifndef HEADSTART_DETAIL_MERGE_HPP
#define HEADSTART_DETAIL_MERGE_HPP

#include "bounds.hpp"
#include "copy.hpp"
#include "min_max.hpp"
#include "rotate.hpp"
#include "scratch.hpp"
#include "uninitialized.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Merging two ranges, each of which is in order. Of two equal elements the one
/// of the first range comes first.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Merges a row that was put aside with the range from `next` to `last`. The
/// place for it begins at `to` and ends where the range does.
template <class T, class It, class Compare>
constexpr void merge_to_front(T *row, T *row_end, It next, It last, It to,
                              Compare &less) {
  for (; row != row_end && next != last; ++to) {
    if (detail::truth(less(*next, *row))) {
      *to = static_cast<iter_moved<It>>(*next);
      ++next;
    } else {
      *to = static_cast<T &&>(*row);
      ++row;
    }
  }
  headstart::move(row, row_end, to);
}
/// Merges the range from `first` to `end` with a row that was put aside. The
/// place for it ends at `to`.
template <class T, class It, class Compare>
constexpr void merge_to_back(It first, It end, T *row, T *row_end, It to,
                             Compare &less) {
  while (first != end && row != row_end) {
    It before = end;
    --before;
    --to;
    if (detail::truth(less(row_end[-1], *before))) {
      *to = static_cast<iter_moved<It>>(*before);
      end = before;
    } else {
      --row_end;
      *to = static_cast<T &&>(*row_end);
    }
  }
  headstart::move_backward(row, row_end,
                           headstart::move_backward(first, end, to));
}

/// The place behind all elements that aren't greater than a value. It is looked
/// for one step away from the end, then two more, then four, and so on, because
/// it is probably near.
template <class It, class T, class Compare>
constexpr It find_upper_from_end(It first, It last, const T &value,
                                 Compare &less) {
  using difference = iter_difference<It>;
  for (difference step = 1; step < last - first;) {
    const It it = last - step;
    if (!detail::truth(less(value, *it))) {
      first = it + difference{1};
      break;
    }
    last = it;
    step = static_cast<difference>(2 * step);
  }
  return detail::find_upper(first, last - first, value, less);
}
/// Merges a range with a row that was put aside and has only a few elements.
/// What comes behind each of them is moved at once.
template <class T, class It, class Compare>
constexpr void insert_row(It first, It end, T *row, T *row_end, It to,
                          Compare &less) {
  while (row != row_end) {
    --row_end;
    const It place = detail::find_upper_from_end(first, end, *row_end, less);
    to = headstart::move_backward(place, end, to);
    *--to = static_cast<T &&>(*row_end);
    end = place;
  }
}

/// Two parts of a range that follow each other, and how many elements they
/// have.
template <class It> struct two_parts {
  It first;
  It middle;
  It last;
  iter_difference<It> left;
  iter_difference<It> right;
};
/// Merges them. The smaller one waits in a place that has room for it.
template <class It, class Compare>
HEADSTART_CONSTEXPR20 void merge_aside(two_parts<It> at, iter_value<It> *place,
                                       Compare &less) {
  using value = iter_value<It>;
  if constexpr (level_of<It> >= level::random_access) {
    if (at.right <= at.left / 8) {
      value *end = headstart::uninitialized_move(at.middle, at.last, place);
      const row_guard<value *> guard{place, end};
      detail::insert_row(at.first, at.middle, place, end, at.last, less);
      return;
    }
  }
  while (!detail::truth(less(*at.middle, *at.first))) {
    if (++at.first == at.middle) {
      return;
    }
    --at.left;
  }
  // From here on nobody has to ask any more where the smallest element is.
  if (at.left <= at.right) {
    value *end = headstart::uninitialized_move(at.first, at.middle, place);
    const row_guard<value *> guard{place, end};
    *at.first = static_cast<iter_moved<It>>(*at.middle);
    detail::merge_to_front(place, end, ++at.middle, at.last, ++at.first, less);
  } else {
    value *end = headstart::uninitialized_move(at.middle, at.last, place);
    const row_guard<value *> guard{place, end};
    detail::merge_to_back(at.first, at.middle, place + 1, end, at.last, less);
    *at.first = static_cast<value &&>(*place);
  }
}

/// Merges them with less room, or none. Then both are split around one element,
/// and their inner parts change places. That leaves two smaller cases.
template <class It, class Compare>
constexpr void merge_parts(two_parts<It> at, room_for<iter_value<It>> room,
                           Compare &less) {
  using difference = iter_difference<It>;
  while (at.left != 0 && at.right != 0) {
    const difference fewer = (headstart::min)(at.left, at.right);
    // GCC 12 has to be told that no room is enough for nothing at all.
    if (room.count != 0 && static_cast<size_t>(fewer) <= room.count) {
      detail::merge_aside(at, room.first, less);
      return;
    }
    if (at.right == 1) {
      const It place = detail::find_upper(at.first, at.left, *at.middle, less);
      headstart::rotate(place, at.middle, at.last);
      return;
    }
    two_parts<It> inner{at.first, at.middle, at.middle, 0, 0};
    if (at.left > at.right) {
      inner.left = static_cast<difference>(at.left / 2);
      headstart::advance(inner.first, inner.left);
      inner.last = detail::find_lower(at.middle, at.right, *inner.first, less);
      inner.right = headstart::distance(at.middle, inner.last);
    } else {
      inner.right = static_cast<difference>(at.right / 2);
      headstart::advance(inner.last, inner.right);
      inner.first = detail::find_upper(at.first, at.left, *inner.last, less);
      inner.left = headstart::distance(at.first, inner.first);
    }
    const It center = headstart::rotate(inner.first, at.middle, inner.last);
    detail::merge_parts<It>(
        {at.first, inner.first, center, inner.left, inner.right}, room, less);
    at.first = center;
    at.middle = inner.last;
    at.left = static_cast<difference>(at.left - inner.left);
    at.right = static_cast<difference>(at.right - inner.right);
  }
}
/// Merges them with a little room that needs no memory of the system.
template <class It, class Compare>
void merge_with_little_room(two_parts<It> at, Compare &less) {
  using value = iter_value<It>;
  constexpr size_t count = sizeof(value) < 1024 ? 1024 / sizeof(value) : 1;
  alignas(value) unsigned char bytes[count * sizeof(value)];
  void *const place = bytes;
  detail::merge_parts(at, {static_cast<value *>(place), count}, less);
}
/// Merges them with memory for the smaller one, if there is enough.
template <class It, class Compare>
HEADSTART_CONSTEXPR20 void merge_with_memory(two_parts<It> at, Compare &less) {
  const scratch<iter_value<It>> memory(
      static_cast<size_t>((headstart::min)(at.left, at.right)));
  detail::merge_parts(at, memory.room(), less);
}
} // namespace detail

/// Merges two ranges into a third one.
template <class A, class B, class Out, class Compare, class... Never>
// NOLINTNEXTLINE(readability-function-size): std has as many parameters.
constexpr Out merge(A first, A last, B other, B other_last, Out to,
                    Compare less, detail::never<Never>...) {
  for (; first != last && other != other_last; ++to) {
    if (detail::truth(less(*other, *first))) {
      *to = *other;
      ++other;
    } else {
      *to = *first;
      ++first;
    }
  }
  return headstart::copy(other, other_last, headstart::copy(first, last, to));
}
template <class A, class B, class Out, class... Never>
constexpr Out merge(A first, A last, B other, B other_last, Out to,
                    detail::never<Never>...) {
  return headstart::merge(first, last, other, other_last, to,
                          detail::by_less());
}

/// Merges two parts of a range that follow each other.
template <class It, class Compare, class... Never>
constexpr void inplace_merge(It first, It middle, It last, Compare less,
                             detail::never<Never>...) {
  const auto left = headstart::distance(first, middle);
  const auto right = headstart::distance(middle, last);
  if (left == 0 || right == 0) {
    return;
  }
  const detail::two_parts<It> parts{first, middle, last, left, right};
  if (detail::lacks_memory<detail::iter_value<It>>()) {
    detail::merge_parts(parts, {nullptr, 0}, less);
  } else {
    detail::merge_with_memory(parts, less);
  }
}
template <class It, class... Never>
constexpr void inplace_merge(It first, It middle, It last,
                             detail::never<Never>...) {
  headstart::inplace_merge(first, middle, last, detail::by_less());
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

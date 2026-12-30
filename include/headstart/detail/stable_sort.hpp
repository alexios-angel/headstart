#ifndef HEADSTART_DETAIL_STABLE_SORT_HPP
#define HEADSTART_DETAIL_STABLE_SORT_HPP

#include "merge.hpp"
#include "neighbors.hpp"
#include "sort.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Sorting in which equal elements keep their order. That needs memory to be
/// quick: numbers are sorted by their digits, other small elements go from one
/// row to another one and back, and large ones are merged where they are.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Sorts both halves of a range and merges them, with as much room as there is.
template <class It, class Compare>
constexpr void sort_by_merging(It first, iter_difference<It> count,
                               room_for<iter_value<It>> room, Compare &less) {
  using difference = iter_difference<It>;
  const It last = first + count;
  if (count <= 8) {
    detail::finish_sorting<false>(first, last, less);
    return;
  }
  const auto left = static_cast<difference>(count / 2);
  const auto right = static_cast<difference>(count - left);
  const It middle = first + left;
  detail::sort_by_merging(first, left, room, less);
  detail::sort_by_merging(middle, right, room, less);
  It before = middle;
  --before;
  if (detail::truth(less(*middle, *before))) {
    detail::merge_parts<It>({first, middle, last, left, right}, room, less);
  }
}

/// Merges the two halves of a row into another one.
template <class T, class Compare>
void merge_rows(const T *from, size_t count, T *to, Compare &less) {
  const T *const middle = from + (count / 2);
  const T *const end = from + count;
  if (!detail::truth(less(*middle, middle[-1]))) {
    headstart::uninitialized_copy(from, end, to);
    return;
  }
  const size_t part = count / 8;
  if (part < 8 || detail::truth(less(middle[part], *(middle - 1 - part)))) {
    detail::merge_halves(from, count, to, less);
    return;
  }
  // They hardly overlap, so most of one comes before most of the other, and a
  // processor guesses that right.
  const T *left = from;
  const T *right = middle;
  while (left != middle && right != end) {
    detail::make(to++, detail::truth(less(*right, *left)) ? *right++ : *left++);
  }
  to = headstart::uninitialized_copy(left, middle, to);
  headstart::uninitialized_copy(right, end, to);
}
/// Sorts a row of small elements. They are in the other row in the end if
/// `goes_over` holds.
template <class T, class Compare>
void sort_rows(T *row, T *other, size_t count, bool goes_over, Compare &less) {
  bool is_done = count <= 4;
  if (is_done) {
    detail::sort_very_few(row, count, less);
  } else if (count > 8 && count <= 16) {
    // It costs next to nothing to ask, and much is nearly in order.
    is_done = detail::is_in_order(row, row + count, less);
  }
  if (is_done) {
    if (goes_over) {
      headstart::uninitialized_copy(row, row + count, other);
    }
    return;
  }
  const size_t half = count / 2;
  detail::sort_rows(row, other, half, !goes_over, less);
  detail::sort_rows(row + half, other + half, count - half, !goes_over, less);
  if (goes_over) {
    detail::merge_rows(row, count, other, less);
  } else {
    detail::merge_rows(other, count, row, less);
  }
}

/// A whole number without a sign for each number, in the same order.
template <class T>
using digits_of = typename sized_integer<sizeof(T)>::without_sign;
template <class T> digits_of<T> to_digits(T value) noexcept {
  using digits = digits_of<T>;
  constexpr auto sign = static_cast<digits>(digits{1} << ((8 * sizeof(T)) - 1));
  if constexpr (is_float<T>) {
    value += T(0); // Now -0 has the same digits as 0, which it is equal to.
    digits bits = 0;
    detail::copy_bytes(&bits, &value, sizeof bits);
    return (bits & sign) != 0 ? ~bits : bits | sign;
  } else {
    return static_cast<digits>(static_cast<digits>(value) ^
                               (has_sign<T> ? sign : digits{0}));
  }
}
/// Where the elements go whose digit is the first one, the second one and so
/// on. Before that, how many there are of each.
struct digit_places {
  size_t place[256];
};
/// Moves elements into another row, in the order of one digit.
template <class T>
void sort_by_digit(const T *from, size_t count, T *to, digit_places &places,
                   size_t shift, digits_of<T> flip) {
  size_t sum = 0;
  for (size_t &place : places.place) {
    const size_t many = place;
    place = sum;
    sum += many;
  }
  for (size_t i = 0; i < count; ++i) {
    const auto digits = static_cast<digits_of<T>>(to_digits(from[i]) ^ flip);
    to[places.place[(digits >> shift) & 255U]++] = from[i];
  }
}
/// Sorts numbers by one digit after the other, beginning with the last one.
/// With `flip` all bits are turned round, so the greatest one comes first.
template <class T>
void sort_by_digits(T *row, T *other, size_t count, digits_of<T> flip) {
  digit_places places[sizeof(T)] = {};
  for (size_t i = 0; i < count; ++i) {
    const auto digits = static_cast<digits_of<T>>(to_digits(row[i]) ^ flip);
    for (size_t digit = 0; digit < sizeof(T); ++digit) {
      ++places[digit].place[(digits >> (8 * digit)) & 255U];
    }
  }
  T *from = row;
  T *to = other;
  const auto digits = static_cast<digits_of<T>>(to_digits(*row) ^ flip);
  for (size_t digit = 0; digit < sizeof(T); ++digit) {
    if (places[digit].place[(digits >> (8 * digit)) & 255U] == count) {
      continue; // They all have the same one.
    }
    detail::sort_by_digit(from, count, to, places[digit], 8 * digit, flip);
    T *const kept = from;
    from = to;
    to = kept;
  }
  if (from != row) {
    detail::copy_bytes(row, from, count * sizeof(T));
  }
}

/// Whether numbers can be sorted by their digits, and from how many on that is
/// the quickest way.
template <class T, class Compare>
inline constexpr bool sorts_by_digits =
    is_plain_order<Compare, T> &&
    (sizeof(T) == 4 || sizeof(T) == 8 || (is_integer<T> && sizeof(T) < 4));
template <class T>
inline constexpr size_t enough_for_digits =
    sizeof(T) == 8 ? 1000 : 50 * sizeof(T);

/// Sorts a row of small elements.
template <class T, class Compare>
void sort_stably(T *row, size_t count, Compare &less) {
  const scratch<T> memory(count);
  const room_for<T> room = memory.room();
  if (room.count == 0) {
    detail::sort_by_merging(row, static_cast<ptrdiff_t>(count), room, less);
    return;
  }
  if constexpr (sorts_by_digits<T, Compare>) {
    if (count >= enough_for_digits<T>) {
      const bool is_up = is_plain_less<Compare, T>;
      detail::sort_by_digits(
          row, room.first, count,
          static_cast<digits_of<T>>(is_up ? 0 : ~digits_of<T>{0}));
      return;
    }
  }
  detail::sort_rows(row, room.first, count, false, less);
}
/// Sorts a range with memory for half of it.
template <class It, class Compare>
HEADSTART_CONSTEXPR20 void sort_with_memory(It first, iter_difference<It> count,
                                            Compare &less) {
  const scratch<iter_value<It>> memory(static_cast<size_t>(count) / 2);
  detail::sort_by_merging(first, count, memory.room(), less);
}
} // namespace detail

/// Puts the elements in order. Equal ones keep theirs.
template <class It, class Compare, class... Never>
constexpr void stable_sort(It first, It last, Compare less,
                           detail::never<Never>...) {
  using value = detail::iter_value<It>;
  const auto count = last - first;
  if (count < 2 || detail::is_soon_in_order(first, last, less)) {
    return;
  }
  if constexpr (detail::is_plain_order<Compare, value> &&
                detail::is_integer<value>) {
    // Nobody can tell equal ones apart.
    if (__builtin_is_constant_evaluated() ||
        !detail::sorts_by_digits<value, Compare> ||
        static_cast<size_t>(count) < detail::enough_for_digits<value>) {
      headstart::sort(first, last, less);
      return;
    }
  }
  if (detail::lacks_memory<value>()) {
    detail::sort_by_merging(first, count, {nullptr, 0}, less);
  } else if constexpr (detail::is_light<It>) {
    if (__builtin_is_constant_evaluated()) {
      detail::sort_with_memory(first, count, less);
    } else {
      detail::sort_stably(__builtin_addressof(*first),
                          static_cast<size_t>(count), less);
    }
  } else {
    detail::sort_with_memory(first, count, less);
  }
}
template <class It, class... Never>
constexpr void stable_sort(It first, It last, detail::never<Never>...) {
  headstart::stable_sort(first, last, detail::by_less());
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

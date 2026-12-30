#ifndef HEADSTART_DETAIL_LIGHT_HPP
#define HEADSTART_DETAIL_LIGHT_HPP

#include "bits.hpp"
#include "blocks.hpp"
#include "construct.hpp"
#include "contiguous.hpp"
#include "unforeseen.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Splitting, merging and sorting small elements without a jump that depends on
/// them. Each of them is copied more often than it had to be, which takes less
/// time than one wrong guess of the processor.
///
/// A test gets elements that aren't const, even if it is a copy that is asked
/// about. C++17 doesn't say that a test has to take const ones, and many
/// programs have some that don't.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Whether the elements of a range are side by side, copies of them are bytes,
/// and small ones. A constructor for everything may take an element that isn't
/// const and do something else with it.
template <class It, class T = block_value<It>>
inline constexpr bool is_light =
    __is_trivially_constructible(T, const T &) &&
    __is_trivially_constructible(T, T &) && ends_as_bytes<T> && sizeof(T) <= 64;
template <class It> inline constexpr bool is_light<It, void> = false;

/// Puts the second one of two elements at a place if the condition holds, and
/// else the first one.
template <class T>
constexpr void put_either(T *to, const T *first, const T *second,
                          bool takes_second) {
  if constexpr (is_simple<T>) {
    const T a = *first;
    const T b = *second;
    *to = takes_second ? b : a;
  } else {
    detail::make(to, *detail::unforeseen(takes_second, second, first));
  }
}

/// Exchanges two elements if the second one is less.
template <class T, class Compare>
constexpr void put_in_order(T &a, T &b, Compare &less) {
  const bool turned = detail::truth(less(b, a));
  const T old[] = {a, b};
  detail::put_either(__builtin_addressof(a), old, old + 1, turned);
  detail::put_either(__builtin_addressof(b), old, old + 1, !turned);
}

/// Merges the two halves of a block, each of which is in order, into another
/// block. If their number is odd, the second half has one element more.
///
/// It goes from both ends at once and takes one element at each. Neither half
/// can run out before the end, so nobody has to ask for that.
template <class T, class Compare>
constexpr void merge_halves(T *from, size_t count, T *to, Compare &less) {
  T *left = from;
  T *right = from + (count / 2);
  T *left_end = right;
  T *right_end = from + count;
  T *to_end = to + count;
  for (size_t pairs = count / 2; pairs > 0; --pairs) {
    const bool from_right = detail::truth(less(*right, *left));
    detail::put_either(to, left, right, from_right);
    ++to;
    right += from_right ? 1 : 0;
    left += from_right ? 0 : 1;
    const bool from_left = detail::truth(less(right_end[-1], left_end[-1]));
    --to_end;
    detail::put_either(to_end, right_end - 1, left_end - 1, from_left);
    left_end -= from_left ? 1 : 0;
    right_end -= from_left ? 0 : 1;
  }
  if (count % 2 != 0) {
    detail::make(to, *(left != left_end ? left : right));
  }
}

/// Moves the last element of a range to where it belongs, and says where that
/// is. All before it are in order.
template <class It, class Compare>
constexpr It insert_last(It first, It last, Compare &less) {
  It before = last;
  --before;
  if (!detail::truth(less(*last, *before))) {
    return last;
  }
  iter_value<It> kept(static_cast<iter_moved<It>>(*last));
  do {
    *last = static_cast<iter_moved<It>>(*before);
    last = before;
  } while (last != first && detail::truth(less(kept, *--before)));
  *last = static_cast<iter_value<It> &&>(kept);
  return last;
}

/// Puts pairs of elements in order, one after the other. The two digits of each
/// number are the places of a pair.
template <int... Pairs, class T, class Compare>
constexpr void put_pairs_in_order(T *row, Compare &less) {
  (detail::put_in_order(row[Pairs / 10], row[Pairs % 10], less), ...);
}
/// Puts eight elements in order with 19 exchanges. It takes no fewer, whatever
/// one does.
template <class T, class Compare>
constexpr void sort_eight(T *row, Compare &less) {
  detail::put_pairs_in_order<2, 13, 46, 57, 4, 15, 26, 37, 1, 23, 45, 67, 24,
                             35, 14, 36, 12, 34, 56>(row, less);
}
/// Puts up to fifteen elements in order.
template <class T, class Compare>
constexpr void sort_very_few(T *row, size_t count, Compare &less) {
  size_t done = 1;
  if (count >= 8) {
    detail::sort_eight(row, less);
    done = 8;
  }
  for (; done < count; ++done) {
    detail::insert_last(row, row + done, less);
  }
}
/// Memory for elements that aren't there yet.
template <class T, size_t Count> union row_of_places {
  HEADSTART_CONSTEXPR20 row_of_places() noexcept {}
  T items[Count];
};
/// The longest row that isn't split any more.
inline constexpr size_t few_light = 20;
/// Puts so few elements in order.
template <class T, class Compare>
HEADSTART_CONSTEXPR20 void sort_few(T *row, size_t count, Compare &less) {
  if (count < 16) {
    detail::sort_very_few(row, count, less);
    return;
  }
  const size_t half = count / 2;
  detail::sort_very_few(row, half, less);
  detail::sort_very_few(row + half, count - half, less);
  row_of_places<T, few_light> merged;
  detail::merge_halves(row, count, merged.items, less);
  for (size_t i = 0; i < count; ++i) {
    detail::make(row + i, merged.items[i]);
  }
}

/// Asks a test about up to 64 elements. Each answer that isn't the right one
/// for this side sets a bit.
///
/// The answers are bytes at first, because compilers know how a processor gives
/// many of these at once.
template <bool Right, class T, class Test>
HEADSTART_ALWAYS_INLINE uint64 find_misplaced(T *from, size_t count,
                                              Test &test) {
  unsigned char answers[64] = {};
  for (size_t i = 0; i < count; ++i) {
    answers[i] = static_cast<unsigned char>(test(from[i]) != Right);
  }
  uint64 bits = 0;
  for (unsigned i = 0; i < 64; i += 8) {
    uint64 eight = 0;
    detail::copy_bytes(&eight, answers + i, sizeof(eight));
    // The product has the eight of them side by side in its first byte.
    constexpr uint64 factor =
        HEADSTART_BIG_ENDIAN ? 0x8040201008040201U : 0x0102040810204080U;
    bits |= ((eight * factor) >> 56U) << i;
  }
  return bits;
}
/// Exchanges two small elements, which may be the same one.
template <class T> void swap_light(T *a, T *b) {
  const T old_a = *a;
  const T old_b = *b;
  detail::make(a, old_b);
  detail::make(b, old_a);
}
/// Exchanges elements of two blocks until all in one of them are right.
template <class T> void swap_misplaced(T *a, uint64 &in_a, T *b, uint64 &in_b) {
  while (in_a != 0 && in_b != 0) {
    detail::swap_light(a + detail::trailing_zeros(in_a),
                       b + detail::trailing_zeros(in_b));
    in_a &= in_a - 1;
    in_b &= in_b - 1;
  }
}
/// Does what split() does for many elements. It looks at 64 of them at a time
/// and exchanges only those that are on the wrong side.
///
/// Edelkamp and Weiss, BlockQuicksort, 2016. libc++ keeps bits, too.
template <class T, class Test> T *split_many(T *first, T *last, Test &test) {
  constexpr ptrdiff_t block = 64;
  uint64 in_left = 0;
  uint64 in_right = 0;
  while (last - first >= 2 * block) {
    if (in_left == 0) {
      in_left = detail::find_misplaced<true>(first, 64, test);
    }
    if (in_right == 0) {
      in_right = detail::find_misplaced<false>(last - block, 64, test);
    }
    detail::swap_misplaced(first, in_left, last - block, in_right);
    first += in_left == 0 ? block : 0;
    last -= in_right == 0 ? block : 0;
  }
  // One of the blocks may be waiting. What nobody has looked at yet is less
  // than another one, or than both.
  const ptrdiff_t count = last - first;
  ptrdiff_t lefts = count < block ? count : block;
  if (in_right != 0) {
    lefts = count - block;
  }
  T *middle = first + lefts;
  if (in_left == 0) {
    in_left =
        detail::find_misplaced<true>(first, static_cast<size_t>(lefts), test);
  }
  if (in_right == 0) {
    in_right = detail::find_misplaced<false>(
        middle, static_cast<size_t>(last - middle), test);
  }
  detail::swap_misplaced(first, in_left, middle, in_right);
  // Those that are still misplaced are all on one side, and go to its border.
  T *const right = middle;
  for (; in_right != 0; in_right &= in_right - 1) {
    detail::swap_light(right + detail::trailing_zeros(in_right), middle);
    ++middle;
  }
  while (in_left != 0) {
    const int at = 63 - detail::leading_zeros(in_left);
    --middle;
    detail::swap_light(first + at, middle);
    in_left ^= uint64{1} << static_cast<unsigned>(at);
  }
  return middle;
}

/// Moves all elements to the front that pass a test, and gives the end of
/// those. The others follow in any order.
///
/// One element is kept aside. The hole that it leaves goes round: the first
/// element of the others fills it, the next one takes that place, and leaves
/// the hole where it was. This happens for each element, whether it passes or
/// not. Only how far the border moves depends on it.
template <class T, class Test>
constexpr T *split(T *first, T *last, Test test) {
  if (first == last) {
    return first;
  }
  if (last - first >= 128 && !__builtin_is_constant_evaluated()) {
    return detail::split_many(first, last, test);
  }
  T kept = *first;
  T *border = first;
  T *hole = first;
  for (T *next = first + 1; next != last; ++next) {
    const bool passes = test(*next);
    detail::make(hole, *border);
    detail::make(border, *next);
    hole = next;
    border += passes ? 1 : 0;
  }
  detail::make(hole, *border);
  detail::make(border, kept);
  return border + (test(kept) ? 1 : 0);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

#ifndef HEADSTART_DETAIL_SORT_HPP
#define HEADSTART_DETAIL_SORT_HPP

#include "heap.hpp"
#include "light.hpp"
#include "merge.hpp"
#include "nearly_sorted.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Sorting: a range is split around one of its elements, and then both parts
/// are, until only a few are left. The page about algorithms in docs/design/
/// says which elements go which way.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The middle one of three elements. `ups` counts how often three went up, less
/// how often they went down.
template <class It, class Compare>
constexpr It middle_of(It a, It b, It c, int &ups, Compare &less) {
  const bool goes_up = detail::truth(less(*a, *b));
  if (goes_up != detail::truth(less(*a, *c))) {
    return a;
  }
  if (detail::truth(less(*b, *c)) != goes_up) {
    return c;
  }
  ups += goes_up ? 1 : -1;
  return b;
}
/// An element that is probably near the middle, if all were in order. In a long
/// range each of the three that it looks at is such a middle itself.
template <class It, class Compare>
constexpr It guess_middle(It first, iter_difference<It> count, int &ups,
                          Compare &less) {
  using difference = iter_difference<It>;
  const auto step = static_cast<difference>(count / 8);
  It a = first;
  It b = first + static_cast<difference>(4 * step);
  It c = first + static_cast<difference>(7 * step);
  if (step >= 16) {
    a = detail::guess_middle(a, step, ups, less);
    b = detail::guess_middle(b, step, ups, less);
    c = detail::guess_middle(c, step, ups, less);
  }
  return detail::middle_of(a, b, c, ups, less);
}

/// Splits a range whose first place is free, and gives the place that is free
/// in the end. That one goes from side to side: what doesn't belong to one of
/// them fills it, and leaves a free place where it was.
template <class It, class Test>
constexpr It split_from_both_ends(It left, It right, Test comes_before) {
  for (;;) {
    do {
      --right;
    } while (left != right && !comes_before(*right));
    if (left == right) {
      return left;
    }
    *left = static_cast<iter_moved<It>>(*right);
    do {
      ++left;
    } while (left != right && comes_before(*left));
    if (left == right) {
      return left;
    }
    *right = static_cast<iter_moved<It>>(*left);
  }
}
/// Splits a range around its first element, the pivot, and says where that is
/// then. An element comes before it if test(element, pivot) holds.
template <bool Light, class It, class Test>
constexpr It split_around(It first, It last, Test test) {
  using value = iter_value<It>;
  value pivot(static_cast<iter_moved<It>>(*first));
  const auto comes_before = [&](auto &&x) { return test(x, pivot); };
  It place = first;
  if constexpr (Light) {
    place = detail::split(first + 1, last, comes_before) - 1;
    // It may be the first one itself, whose value ends when a new one begins.
    detail::make(first, value(*place));
  } else {
    place = detail::split_from_both_ends(first, last, comes_before);
  }
  *place = static_cast<value &&>(pivot);
  return place;
}

/// Puts the last few elements in order that aren't worth another split.
template <bool Light, class It, class Compare>
constexpr void finish_sorting(It first, It last, Compare &less) {
  if constexpr (Light) {
    detail::sort_few(first, static_cast<size_t>(last - first), less);
  } else if (first != last) {
    for (It it = first; ++it != last;) {
      detail::insert_last(first, it, less);
    }
  }
}
/// How many these are at most.
template <bool Light>
inline constexpr int few_left = Light ? static_cast<int>(few_light) : 6;

/// Moves the first element to where it belongs: none before it is greater, and
/// none behind it is less.
template <bool Light, class It, class Compare>
constexpr It place_first(It first, It last, Compare &less) {
  using value = iter_value<It>;
  return detail::split_around<Light>(
      first, last,
      [&less](auto &x, value &pivot) { return detail::truth(less(x, pivot)); });
}
/// The same, but if nine elements far from each other were in order, `ups` is 4
/// or -4. Then a processor guesses well, and large elements should rather stay
/// where they are.
template <bool Light, class It, class Compare>
constexpr It place_pivot(It first, It last, [[maybe_unused]] int ups,
                         Compare &less) {
  if constexpr (Light && !is_simple<iter_value<It>>) {
    if (ups == 4 || ups == -4) {
      return detail::place_first<false>(first, last, less);
    }
  }
  return detail::place_first<Light>(first, last, less);
}
/// Whether the first element of a range is equal to the one before it, which
/// none here is less than. Then all that are equal, too, go to the front, where
/// they belong, and the range begins behind them.
template <bool Light, class It, class Compare>
constexpr bool skip_equal(It &first, It last, Compare &less) {
  using value = iter_value<It>;
  It before = first;
  --before;
  if (detail::truth(less(*before, *first))) {
    return false;
  }
  first =
      detail::split_around<Light>(first, last, [&less](auto &x, value &pivot) {
        return !detail::truth(less(pivot, x));
      });
  ++first;
  return true;
}

/// How many bad splits a range of this length may have.
template <class Count> constexpr int chances_for(Count count) {
  int chances = 1;
  for (; count > 1; count /= 2) {
    ++chances;
  }
  return chances;
}
/// Sorts a range by splitting it. `chances` is how many bad splits it may still
/// have. After the last one it becomes a heap, which takes longer on average,
/// but never much longer than that. Unless the range is the first part of all,
/// the element before it is an old pivot.
template <bool Light, class It, class Compare>
constexpr void sort_parts(It first, It last, Compare &less, int chances,
                          bool is_first) {
  while (last - first > few_left<Light>) {
    const auto count = last - first;
    if (chances == 0) {
      heap<It, Compare>(first, last, less).sort_any();
      return;
    }
    int ups = 0;
    const It middle = detail::guess_middle(first, count, ups, less);
    detail::swap_places(first, middle);
    if (!is_first && detail::skip_equal<Light>(first, last, less)) {
      continue;
    }
    const It pivot = detail::place_pivot<Light>(first, last, ups, less);
    It behind = pivot;
    ++behind;
    const auto left = pivot - first;
    const auto right = last - behind;
    chances -= (headstart::min)(left, right) < count / 8 ? 1 : 0;
    // The smaller part comes first, so few calls are inside of each other.
    if (left < right) {
      detail::sort_parts<Light>(first, pivot, less, chances, is_first);
      first = behind;
      is_first = false;
    } else {
      detail::sort_parts<Light>(behind, last, less, chances, false);
      last = pivot;
    }
  }
  detail::finish_sorting<Light>(first, last, less);
}
template <bool Light, class It, class Compare>
constexpr void sort_all(It first, It last, Compare &less);
/// Sorts a range in which only a few elements aren't where they belong. If it
/// isn't one, the answer is false. `end` is where its first order breaks.
template <bool Light, class It, class Compare>
bool sort_nearly_sorted(It first, It end, It last, bool goes_down,
                        Compare &less) {
  const bool began_up = !goes_down;
  if (!detail::breaks_rarely(first, end, last, goes_down, less)) {
    return false;
  }
  if (goes_down) {
    headstart::reverse(first, last);
  }
  if (goes_down || !began_up) {
    end = detail::last_in_order(first, last, less);
    if (end == last) {
      return true;
    }
    ++end;
  }
  if (last - first <= 128) {
    return detail::insert_all(first, end, last, less);
  }
  It top = --end;
  top = detail::leave_strangers_behind(first, top, last, less);
  if (top == last) {
    return false;
  }
  ++top;
  detail::sort_all<Light>(top, last, less);
  detail::merge_with_little_room<It>(
      {first, top, last, top - first, last - top}, less);
  return true;
}
template <bool Light, class It, class Compare>
constexpr void sort_all(It first, It last, Compare &less) {
  const auto count = last - first;
  if (count < 2) {
    return;
  }
  bool goes_down = false;
  const It end = detail::end_of_run(first, last, goes_down, less);
  if (end == last) {
    if (goes_down) {
      headstart::reverse(first, last);
    }
    return;
  }
  if (count >= 16 && !__builtin_is_constant_evaluated() &&
      detail::sort_nearly_sorted<Light>(first, end, last, goes_down, less)) {
    return;
  }
  detail::sort_parts<Light>(first, last, less, detail::chances_for(count),
                            true);
}

/// Exchanges numbers from both ends until those before `left` aren't greater
/// than the pivot, and those behind `right` aren't less.
template <class It>
constexpr void split_numbers(It &left, It &right, const iter_value<It> pivot) {
  while (left <= right) {
    while (*left < pivot) {
      ++left;
    }
    while (pivot < *right) {
      --right;
    }
    if (left <= right) {
      const iter_value<It> kept = *left;
      *left = *right;
      *right = kept;
      ++left;
      --right;
    }
  }
}
/// Puts numbers in order with few expressions. That is what counts while the
/// program is compiled, where a wrong guess costs nothing.
template <class It> constexpr void sort_numbers(It first, It last) {
  using value = iter_value<It>;
  while (last - first > 1) {
    It left = first;
    It right = last;
    --right;
    // Three places far from each other. Often a constant is made of a few parts
    // that are in order, and the middle one may be the beginning of a part.
    const auto step = static_cast<iter_difference<It>>((last - first) / 4);
    It place = right - step;
    const value a = *place;
    place -= step;
    const value b = *place;
    place -= step;
    const value c = *place;
    const bool is_up = a < b;
    value pivot = b;
    if (is_up != (a < c)) {
      pivot = a;
    } else if (is_up != (b < c)) {
      pivot = c;
    }
    detail::split_numbers(left, right, pivot);
    if (right - first < last - left) {
      detail::sort_numbers(first, ++right);
      first = left;
    } else {
      detail::sort_numbers(left, last);
      last = ++right;
    }
  }
}
/// Puts elements in order while the program is compiled.
template <class It, class Compare>
constexpr void sort_in_constant(It first, It last, Compare &less) {
  using value = iter_value<It>;
  if constexpr (is_plain_order<Compare, value>) {
    detail::sort_numbers(first, last);
    if constexpr (!is_plain_less<Compare, value>) {
      headstart::reverse(first, last);
    }
  } else {
    detail::sort_all<false>(first, last, less);
  }
}
/// Puts elements in order in the way that suits them.
template <class It, class Compare>
constexpr void sort_range(It first, It last, Compare &less) {
  if (__builtin_is_constant_evaluated()) {
    detail::sort_in_constant(first, last, less);
  } else if constexpr (!detail::is_light<It>) {
    detail::sort_all<false>(first, last, less);
  } else if (first != last) {
    auto *const begin = __builtin_addressof(*first);
    detail::sort_all<true>(begin, begin + (last - first), less);
  }
}
} // namespace detail

/// Puts the elements in order. Equal ones may change places.
template <class It, class Compare, class... Never>
constexpr void sort(It first, It last, Compare less, detail::never<Never>...) {
  detail::sort_range(first, last, less);
}
template <class It, class... Never>
constexpr void sort(It first, It last, detail::never<Never>...) {
  headstart::sort(first, last, detail::by_less());
}

/// Puts the elements of a heap in order.
template <class It, class Compare, class... Never>
constexpr void sort_heap(It first, It last, Compare less,
                         detail::never<Never>...) {
  // Nothing takes less time, although it doesn't need a heap.
  headstart::sort(first, last, less);
}
template <class It, class... Never>
constexpr void sort_heap(It first, It last, detail::never<Never>...) {
  headstart::sort(first, last, detail::by_less());
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

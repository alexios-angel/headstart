#ifndef HEADSTART_DETAIL_NEARLY_SORTED_HPP
#define HEADSTART_DETAIL_NEARLY_SORTED_HPP

#include "light.hpp"
#include "min_max.hpp"
#include "neighbors.hpp"
#include "rotate.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Ranges that were in order until somebody changed a few elements. Most of
/// what a program sorts is like that.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The end of the elements at the beginning that are in order, or that go down
/// all the time. There are at least two elements.
template <class It, class Compare>
constexpr It end_of_run(It first, It last, bool &goes_down, Compare &less) {
  It next = first;
  ++next;
  goes_down = detail::truth(less(*next, *first));
  for (++first; ++next != last; ++first) {
    if (detail::truth(less(*next, *first)) != goes_down) {
      break;
    }
  }
  return next;
}
/// Whether a range is in order now. It is turned round if it was upside down.
template <class It, class Compare>
constexpr bool is_soon_in_order(It first, It last, Compare &less) {
  bool goes_down = false;
  if (detail::end_of_run(first, last, goes_down, less) != last) {
    return false;
  }
  if (goes_down) {
    headstart::reverse(first, last);
  }
  return true;
}

/// Whether most neighbors at the beginning of a range go the same way, and says
/// whether that is down. `it` is the first element that doesn't go on as the
/// first two did. Of random elements three or four are enough to see it.
template <class It, class Compare>
constexpr bool breaks_rarely(It first, It it, It last, bool &goes_down,
                             Compare &less) {
  using difference = iter_difference<It>;
  auto goes_on = static_cast<difference>((it - first) - 1);
  difference breaks = 1;
  It before = it;
  for (int left = 64; left > 0 && ++it != last; --left) {
    ++(detail::truth(less(*it, *before)) == goes_down ? goes_on : breaks);
    before = it;
    if ((headstart::min)(goes_on, breaks) * 8 > (it - first) + 8) {
      return false;
    }
  }
  goes_down = goes_down == (breaks < goes_on);
  return true;
}

/// Moves the elements from `it` on to where they belong, one after the other.
/// All before it are in order. If they have to go too far, some are left, and
/// the answer is false.
template <class It, class Compare>
constexpr bool insert_all(It first, It it, It last, Compare &less) {
  auto steps_left = (last - first) * 2;
  for (; it != last; ++it) {
    steps_left -= it - detail::insert_last(first, it, less);
    if (steps_left < 0) {
      return false;
    }
  }
  return true;
}
/// How many elements in a row have to be strangers before those in front of
/// them are doubted.
inline constexpr int many_strangers = 8;
/// Goes back over a few elements that are greater than the last one of these
/// strangers, at `next`. Then all eight are looked at once more. If more than a
/// few are greater, nothing happens.
template <class It, class Compare>
constexpr void go_back(It first, It &top, It &next, Compare &less) {
  constexpr iter_difference<It> step = many_strangers;
  It it = top;
  for (int left = many_strangers; left > 0; --left) {
    if (it == first) {
      // All in front are too large. The first of the eight takes the place.
      next -= step - 1;
      detail::swap_places(first, next);
      top = first;
      return;
    }
    --it;
    if (!detail::truth(less(*next, *it))) {
      top = it;
      next -= step;
      return;
    }
  }
}
/// Leaves an element behind if it is less than one before it, and moves the
/// others up. In the end one range that is in order and one with the strangers
/// follow each other. Returns the last element of the first one, or `last` if
/// there are too many strangers. `top` is the last element that is in order at
/// the beginning, and the next one isn't.
template <class It, class Compare>
constexpr It leave_strangers_behind(It first, It top, It last, Compare &less) {
  int in_a_row = 0;
  It next = top;
  for (++next; next != last; ++next) {
    if (!detail::truth(less(*next, *top))) {
      detail::swap_places(++top, next);
      in_a_row = 0;
      continue;
    }
    if ((next - top) * 8 > (next - first) + 64) {
      return last;
    }
    if (++in_a_row == many_strangers) {
      detail::go_back(first, top, next, less);
      in_a_row = 0;
    }
  }
  return top;
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

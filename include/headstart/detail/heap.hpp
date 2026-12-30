#ifndef HEADSTART_DETAIL_HEAP_HPP
#define HEADSTART_DETAIL_HEAP_HPP

#include "contiguous.hpp"
#include "predicates.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Heaps: rows of elements in which none is less than the two at twice its
/// place. So the largest one is at the front, and is replaced quickly.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
/// The part of a range that is a heap, and what its elements are compared with.
/// An element that goes up or down leaves a hole, through which the others
/// move.
template <class It, class Compare> class heap {
  using difference = iter_difference<It>;
  using value = iter_value<It>;

public:
  constexpr heap(It first, It last, Compare &less)
      : first_(first), count_(last - first), less_(less) {}

  /// Makes a heap of elements in any order.
  constexpr void make() {
    for (auto at = static_cast<difference>(count_ / 2); at > 0;) {
      --at;
      value kept = static_cast<iter_moved<It>>(first_[at]);
      rise(sink(at), at, static_cast<value &&>(kept));
    }
  }
  /// Adds the last element to the heap that all before it are.
  constexpr void push() {
    const auto at = static_cast<difference>(count_ - 1);
    value kept = static_cast<iter_moved<It>>(first_[at]);
    rise(at, 0, static_cast<value &&>(kept));
  }
  /// Exchanges the largest element for one that isn't in the heap.
  constexpr void replace_top(It other) {
    value kept = static_cast<iter_moved<It>>(*other);
    *other = static_cast<iter_moved<It>>(*first_);
    put_at_top(static_cast<value &&>(kept));
  }
  /// Overwrites the largest element with another one.
  constexpr void put_at_top(value &&kept) {
    rise(sink(0), 0, static_cast<value &&>(kept));
  }
  /// Moves the largest element behind the others, which are a heap again.
  constexpr void pop() {
    --count_;
    replace_top(first_ + count_);
  }
  /// Puts elements in order that aren't a heap yet.
  constexpr void sort_any() {
    make();
    while (count_ > 1) {
      pop();
    }
  }

private:
  /// Moves the hole up from a place, but not above `top`, until the value fits
  /// in.
  constexpr void rise(difference at, difference top, value &&kept) {
    while (at > top) {
      const auto parent = static_cast<difference>((at - 1) / 2);
      if (!detail::truth(less_(first_[parent], kept))) {
        break;
      }
      first_[at] = static_cast<iter_moved<It>>(first_[parent]);
      at = parent;
    }
    first_[at] = static_cast<value &&>(kept);
  }

  /// Moves the hole down to the end, along the larger elements, and says where
  /// it is then. Most values belong there, so nobody asks on the way.
  constexpr difference sink(difference at) {
    It hole = first_ + at;
    It child = hole;
    for (const auto inner = static_cast<difference>(count_ / 2); at < inner;) {
      child += static_cast<difference>(at + 1);
      at = static_cast<difference>((2 * at) + 1);
      if (at + 1 < count_) {
        choose_larger(child, at);
      }
      *hole = static_cast<iter_moved<It>>(*child);
      hole = child;
    }
    return at;
  }
  /// Goes from an element to the next one if that is larger. Nobody can foresee
  /// it. The first form is the quicker one if comparing takes no time, and else
  /// a compiler would make a branch of it.
  constexpr void choose_larger(It &child, difference &at) {
    It right = child;
    ++right;
    const bool is_larger = detail::truth(less_(*child, *right));
    if constexpr (is_simple<value>) {
      if (is_larger) {
        child = right;
        ++at;
      }
    } else {
      const difference step = is_larger ? 1 : 0;
      child += step;
      at += step;
    }
  }

  It first_;
  difference count_;
  Compare &less_;
};
} // namespace detail

/// Makes a heap of a range.
template <class It, class Compare, class... Never>
constexpr void make_heap(It first, It last, Compare less,
                         detail::never<Never>...) {
  detail::heap<It, Compare>(first, last, less).make();
}
template <class It, class... Never>
constexpr void make_heap(It first, It last, detail::never<Never>...) {
  headstart::make_heap(first, last, detail::by_less());
}
/// Adds the last element to the heap that all before it are.
template <class It, class Compare, class... Never>
constexpr void push_heap(It first, It last, Compare less,
                         detail::never<Never>...) {
  if (last - first > 1) {
    detail::heap<It, Compare>(first, last, less).push();
  }
}
template <class It, class... Never>
constexpr void push_heap(It first, It last, detail::never<Never>...) {
  headstart::push_heap(first, last, detail::by_less());
}
/// Moves the largest element of a heap to the end. The others are a heap again.
template <class It, class Compare, class... Never>
constexpr void pop_heap(It first, It last, Compare less,
                        detail::never<Never>...) {
  if (last - first > 1) {
    detail::heap<It, Compare>(first, last, less).pop();
  }
}
template <class It, class... Never>
constexpr void pop_heap(It first, It last, detail::never<Never>...) {
  headstart::pop_heap(first, last, detail::by_less());
}

/// The first element that is greater than the one above it, or the end. All
/// before it are a heap.
template <class It, class Compare, class... Never>
[[nodiscard]] constexpr It is_heap_until(It first, It last, Compare less,
                                         detail::never<Never>...) {
  using difference = detail::iter_difference<It>;
  const difference count = last - first;
  for (difference at = 1; at < count; ++at) {
    const auto parent = static_cast<difference>((at - 1) / 2);
    if (detail::truth(less(first[parent], first[at]))) {
      return first + at;
    }
  }
  return last;
}
template <class It, class... Never>
[[nodiscard]] constexpr It is_heap_until(It first, It last,
                                         detail::never<Never>...) {
  return headstart::is_heap_until(first, last, detail::by_less());
}
/// Whether a range is a heap.
template <class It, class Compare, class... Never>
[[nodiscard]] constexpr bool is_heap(It first, It last, Compare less,
                                     detail::never<Never>...) {
  return headstart::is_heap_until(first, last, less) == last;
}
template <class It, class... Never>
[[nodiscard]] constexpr bool is_heap(It first, It last,
                                     detail::never<Never>...) {
  return headstart::is_heap(first, last, detail::by_less());
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

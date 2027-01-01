#ifndef HEADSTART_DETAIL_ROTATE_HPP
#define HEADSTART_DETAIL_ROTATE_HPP

#include "array_types.hpp"
#include "blocks.hpp"
#include "contiguous.hpp"
#include "swap.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Turning a range round, and exchanging its two parts.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
/// Exchanges two elements. Simple values have no swap of their own that would
/// have to be found.
template <class A, class B> constexpr void swap_places(const A &a, const B &b) {
  if constexpr (is_simple<iter_value<A>> &&
                is_same_v<iter_reference<A>, iter_value<A> &> &&
                is_same_v<iter_reference<A>, iter_reference<B>>) {
    const iter_value<A> old = *a;
    *a = *b;
    *b = old;
  } else if constexpr (is_bounded_array_v<iter_value<A>>) {
    // *a and *b. In a constant, Visual Studio takes that for the whole table
    // if it is the first row of one.
    detail::swap_values((&*a)[0], (&*b)[0]);
  } else {
    detail::swap_values(*a, *b);
  }
}

/// Turns a range round whose length isn't known.
template <class It> constexpr void reverse_by_steps(It first, It last) {
  while (first != last) {
    --last;
    if (first == last) {
      return; // The one in the middle stays.
    }
    detail::swap_places(first, last);
    ++first;
  }
}

/// Some bytes as one value, so that they stay in a register.
template <size_t Size> struct piece {
#if HEADSTART_ROWS
  using type __attribute__((__vector_size__(Size))) = unsigned char;
#else
  struct type {
    unsigned char bytes[Size];
  };
#endif
};
/// Exchanges as much of two blocks as there are whole steps, and says how much
/// is left.
template <size_t Step>
size_t swap_by_steps(unsigned char *&a, unsigned char *&b,
                     size_t count) noexcept {
  unsigned char *left = a;
  unsigned char *right = b;
  for (; count >= Step; count -= Step) {
    typename piece<Step>::type kept_left;
    typename piece<Step>::type kept_right;
    detail::copy_bytes(&kept_left, left, Step);
    detail::copy_bytes(&kept_right, right, Step);
    detail::copy_bytes(left, &kept_right, Step);
    detail::copy_bytes(right, &kept_left, Step);
    left += Step;
    right += Step;
  }
  a = left;
  b = right;
  return count;
}
/// Exchanges two blocks that don't overlap. This and the next one are templates
/// only because GCC reads a loop in half the time then.
template <int = 0>
void swap_blocks(unsigned char *a, unsigned char *b, size_t count) noexcept {
  count = detail::swap_by_steps<16>(a, b, count);
  count = detail::swap_by_steps<4>(a, b, count);
  detail::swap_by_steps<1>(a, b, count);
}

/// Exchanges two blocks of bytes that follow each other.
template <int = 0>
void rotate_blocks(unsigned char *first, size_t left, size_t right) noexcept {
  constexpr size_t room = 1024;
  // The smaller block changes places with as much of the larger one, which
  // brings one of them to where it belongs. The rest is a smaller case.
  while (left > room && right > room) {
    const size_t both = left < right ? left : right;
    detail::swap_blocks(first, first + left, both);
    first += both;
    (left < right ? right : left) -= both;
  }
  unsigned char kept[room];
  if (left < right) {
    detail::copy_bytes(kept, first, left);
    detail::move_bytes(first, first + left, right);
    detail::copy_bytes(first + right, kept, left);
  } else {
    detail::copy_bytes(kept, first + left, right);
    detail::move_bytes(first + right, first, left);
    detail::copy_bytes(first, kept, right);
  }
}

/// Rotates with one swap for each element at most. Every swap brings one
/// element to where it belongs.
template <class It> constexpr It rotate_by_swaps(It first, It middle, It last) {
  It next = middle;
  // At the end of the first round, `first` is where the old beginning is now.
  while (next != last) {
    if (first == middle) {
      middle = next;
    }
    detail::swap_places(first, next);
    ++first;
    ++next;
  }
  const It result = first;
  next = middle;
  while (first != middle) {
    detail::swap_places(first, next);
    ++first;
    ++next;
    if (next == last) {
      next = middle;
    } else if (first == middle) {
      middle = next;
    }
  }
  return result;
}
} // namespace detail

/// Turns a range round, so that the last element comes first.
template <class It, class... Never>
constexpr void reverse(It first, It last, detail::never<Never>...) {
  if constexpr (detail::level_of<It> >= detail::level::random_access) {
    for (auto pairs = (last - first) / 2; pairs > 0; --pairs) {
      --last;
      detail::swap_places(first, last);
      ++first;
    }
  } else {
    detail::reverse_by_steps(first, last);
  }
}

/// Exchanges the two parts of a range, so that `middle` comes first. Returns
/// where the old first element is now.
template <class It, class... Never>
constexpr It rotate(It first, It middle, It last, detail::never<Never>...) {
  if (first == middle) {
    return last;
  }
  if (middle == last) {
    return first;
  }
  if constexpr (detail::copies_block<It, It>) {
    if (!__builtin_is_constant_evaluated()) {
      using value = detail::iter_value<It>;
      void *const begin = __builtin_addressof(*first);
      detail::rotate_blocks(static_cast<unsigned char *>(begin),
                            detail::bytes_of<value>(middle - first),
                            detail::bytes_of<value>(last - middle));
      return first + (last - middle);
    }
  }
  return detail::rotate_by_swaps(first, middle, last);
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

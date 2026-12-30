#ifndef HEADSTART_TESTS_CONTAINERS_ALLOCATORS_HPP
#define HEADSTART_TESTS_CONTAINERS_ALLOCATORS_HPP

/// \file
/// Allocators for tests of containers.

#include "check.hpp"

#include <headstart/memory.hpp>

/// What an allocator does when its container is assigned or exchanged.
enum follows { never = 0, copies = 1, moves = 2, swaps = 4 };

struct no_memory {};
/// The number of the allocator that has no memory now.
inline int numbered_failure = 0;

/// An allocator with a number. Only one with the same number can give back what
/// it has allocated. `Follows` says when it goes along with the elements.
template <class T, int Follows = never> struct numbered_allocator {
  using value_type = T;
  using propagate_on_container_copy_assignment =
      headstart::bool_constant<(Follows & copies) != 0>;
  using propagate_on_container_move_assignment =
      headstart::bool_constant<(Follows & moves) != 0>;
  using propagate_on_container_swap =
      headstart::bool_constant<(Follows & swaps) != 0>;
  template <class U> struct rebind {
    using other = numbered_allocator<U, Follows>;
  };

  int number;

  constexpr explicit numbered_allocator(int as) : number(as) {}
  template <class U>
  constexpr numbered_allocator(const numbered_allocator<U, Follows> &other)
      : number(other.number) {}

  /// The number is in front of the elements, so that a wrong one is seen.
  constexpr T *allocate(headstart::size_t count) {
#if HEADSTART_EXCEPTIONS
    if (!__builtin_is_constant_evaluated() && number == numbered_failure) {
      throw no_memory();
    }
#endif
    T *const block = headstart::allocator<T>().allocate(count + 1);
    headstart::construct_at(block, static_cast<T>(number));
    return block + 1;
  }
  constexpr void deallocate(T *place, headstart::size_t count) {
    CHECK(place[-1] == static_cast<T>(number));
    headstart::destroy_at(place - 1);
    headstart::allocator<T>().deallocate(place - 1, count + 1);
  }
  friend constexpr bool operator==(const numbered_allocator &a,
                                   const numbered_allocator &b) {
    return a.number == b.number;
  }
  friend constexpr bool operator!=(const numbered_allocator &a,
                                   const numbered_allocator &b) {
    return a.number != b.number;
  }
};

#endif

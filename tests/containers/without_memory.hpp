#ifndef HEADSTART_TESTS_CONTAINERS_WITHOUT_MEMORY_HPP
#define HEADSTART_TESTS_CONTAINERS_WITHOUT_MEMORY_HPP

/// \file
/// What is left when the memory runs out while a container is copied or moved.

#include "check.hpp"

#include <headstart/memory.hpp>
#include <headstart/vector.hpp>

#if HEADSTART_EXCEPTIONS

/// How many pieces of memory there still are, and how many nobody has given
/// back.
inline int pieces_left = 1000;
inline int pieces_taken = 0;
struct nothing_left {};

/// Only one with the same number can give back what it has allocated.
template <class T> struct rationed_allocator {
  using value_type = T;
  int number;

  rationed_allocator(int as = 1) : number(as) {}
  template <class U>
  rationed_allocator(const rationed_allocator<U> &other)
      : number(other.number) {}

  [[nodiscard]] T *allocate(headstart::size_t count) {
    if (pieces_left == 0) {
      throw nothing_left();
    }
    --pieces_left;
    ++pieces_taken;
    return headstart::allocator<T>().allocate(count);
  }
  void deallocate(T *place, headstart::size_t count) {
    --pieces_taken;
    headstart::allocator<T>().deallocate(place, count);
  }
  friend bool operator==(const rationed_allocator &a,
                         const rationed_allocator &b) {
    return a.number == b.number;
  }
  friend bool operator!=(const rationed_allocator &a,
                         const rationed_allocator &b) {
    return a.number != b.number;
  }
};
/// An element that needs memory of its own.
using rationed_row = headstart::vector<int, rationed_allocator<int>>;

/// Does something with one piece of memory more each time, until it works. It
/// has to fail at three pieces at least, and to give everything back.
template <class Action> void runs_out_of_memory(Action action) {
  const int before = pieces_taken;
  int pieces = 0;
  for (bool works = false; !works;) {
    pieces_left = pieces;
    try {
      action();
      works = true;
    } catch (const nothing_left &) {
      ++pieces;
    }
    pieces_left = 1000;
    CHECK_EQ(pieces_taken, before);
  }
  CHECK(pieces > 2);
}

/// Copies and moves a container with elements that need memory. The allocator
/// has another number than that of the original.
template <class C, class Alloc>
void is_copied_without_memory(const C &original, const Alloc &other) {
  runs_out_of_memory([&] {
    const C copy(original);
    CHECK(copy == original);
  });
  runs_out_of_memory([&] {
    const C copy(original, other);
    CHECK(copy == original);
  });
  runs_out_of_memory([&] {
    C copy(other);
    copy = original;
    CHECK(copy == original);
    C smaller(original);
    smaller.clear();
    copy = smaller;
    CHECK(copy.empty());
  });
  // The memory of the one doesn't fit to the other, so each element moves.
  runs_out_of_memory([&] {
    C source(original);
    const C moved(static_cast<C &&>(source), other);
    CHECK(moved == original);
  });
  runs_out_of_memory([&] {
    C source(original);
    C moved(other);
    moved = static_cast<C &&>(source);
    CHECK(moved == original);
  });
}

#endif
#endif

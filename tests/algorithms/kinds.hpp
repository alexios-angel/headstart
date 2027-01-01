#ifndef HEADSTART_TESTS_ALGORITHMS_KINDS_HPP
#define HEADSTART_TESTS_ALGORITHMS_KINDS_HPP

/// \file
/// Iterators that can do no more than their kind has to, so an algorithm that
/// asks for more doesn't compile. Most tests go through all kinds, because
/// Headstart takes another way for a pointer than for the others.

#include "check.hpp"

#include <headstart/iterator.hpp>

#include <initializer_list>

namespace kinds {
namespace hs = headstart;
using hs::detail::level;

template <class T, class Tag> struct walker {
  using iterator_category = Tag;
  using value_type = hs::remove_cv_t<T>;
  using difference_type = hs::ptrdiff_t;
  using pointer = T *;
  using reference = T &;
  static constexpr level kind() { return hs::detail::level_of<walker>; }

  T *place = nullptr;

  constexpr T &operator*() const { return *place; }
  constexpr T *operator->() const { return place; }
  constexpr walker &operator++() {
    ++place;
    return *this;
  }
  constexpr walker operator++(int) {
    const walker old = *this;
    ++place;
    return old;
  }
  constexpr walker &operator--() {
    static_assert(kind() >= level::bidirectional);
    --place;
    return *this;
  }
  constexpr walker operator--(int) {
    static_assert(kind() >= level::bidirectional);
    const walker old = *this;
    --place;
    return old;
  }
  constexpr walker &operator+=(difference_type n) {
    static_assert(kind() >= level::random_access);
    place += n;
    return *this;
  }
  constexpr walker &operator-=(difference_type n) {
    static_assert(kind() >= level::random_access);
    place -= n;
    return *this;
  }
  constexpr T &operator[](difference_type n) const {
    static_assert(kind() >= level::random_access);
    return place[n];
  }
  friend constexpr walker operator+(walker it, difference_type n) {
    return it += n;
  }
  friend constexpr walker operator+(difference_type n, walker it) {
    return it += n;
  }
  friend constexpr walker operator-(walker it, difference_type n) {
    return it -= n;
  }
  friend constexpr difference_type operator-(walker a, walker b)
#if HEADSTART_CONCEPTS
    requires(kind() >= level::random_access) // A concept asks for it.
#endif
  {
    static_assert(kind() >= level::random_access);
    return a.place - b.place;
  }
  friend constexpr bool operator==(walker a, walker b) {
    return a.place == b.place;
  }
  friend constexpr bool operator!=(walker a, walker b) {
    return a.place != b.place;
  }
  friend constexpr bool operator<(walker a, walker b) {
    static_assert(kind() >= level::random_access);
    return a.place < b.place;
  }
  friend constexpr bool operator>(walker a, walker b) { return b < a; }
  friend constexpr bool operator<=(walker a, walker b) { return !(b < a); }
  friend constexpr bool operator>=(walker a, walker b) { return !(a < b); }

  // Whoever writes these means something else.
  void operator&() const = delete;
  template <class U> friend void operator,(const walker &, U &&) = delete;
  template <class U> friend void operator,(U &&, const walker &) = delete;
  // A number of another type has to be converted before a jump.
  template <class U> void operator+=(U) = delete;
  template <class U> void operator-=(U) = delete;
  template <class U> void operator[](U) const = delete;
};

/// Makes an iterator of one kind from a pointer.
template <class Tag> struct maker {
  template <class T> constexpr walker<T, Tag> operator()(T *place) const {
    return walker<T, Tag>{place};
  }
};
struct pointer_maker {
  template <class T> constexpr T *operator()(T *place) const { return place; }
};

/// Where an iterator of any kind is.
template <class T> constexpr T *place(T *it) { return it; }
template <class T, class Tag> constexpr T *place(const walker<T, Tag> &it) {
  return it.place;
}

/// Calls a test with a maker for each kind that can do at least as much as
/// this one. The last one makes pointers.
template <level Least, class Test> constexpr void each(Test test) {
  if constexpr (Least <= level::input) {
    test(maker<hs::input_iterator_tag>());
  }
  if constexpr (Least <= level::forward) {
    test(maker<hs::forward_iterator_tag>());
  }
  if constexpr (Least <= level::bidirectional) {
    test(maker<hs::bidirectional_iterator_tag>());
  }
  test(maker<hs::random_access_iterator_tag>());
  test(maker<hs::contiguous_iterator_tag>());
  test(pointer_maker());
}

/// Whether an array has these elements.
template <class T, hs::size_t N, class U = T>
constexpr bool holds(const T (&array)[N], std::initializer_list<U> elements) {
  if (elements.size() != N) {
    return false;
  }
  const T *it = array;
  for (const U &element : elements) {
    if (!(*it == element)) {
      return false;
    }
    ++it;
  }
  return true;
}

/// Whether two arrays have the same elements in any order, as far as the first
/// `size` of them count.
template <class T, hs::size_t N>
constexpr bool has_all_of(const T (&a)[N], const T (&b)[N], int size) {
  for (int i = 0; i < size; ++i) {
    int more = 0;
    for (int k = 0; k < size; ++k) {
      more += (a[k] == a[i] ? 1 : 0) - (b[k] == a[i] ? 1 : 0);
    }
    if (more != 0) {
      return false;
    }
  }
  return true;
}

/// Small numbers that look random, and are always the same ones.
struct dice {
  unsigned state = 2463534242U;
  constexpr int below(int end) {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return static_cast<int>(state % static_cast<unsigned>(end));
  }
};

/// A number that stands for more: it can't be copied as bytes, says when its
/// value was moved away, and forbids to ask for its address with &.
struct careful {
  int value = 0;
  bool is_moved = false;
  constexpr careful() = default;
  constexpr careful(int number) : value(number) {}
  constexpr careful(const careful &other) : value(other.value) {}
  constexpr careful(careful &&other) noexcept : value(other.value) {
    other.is_moved = true;
  }
  constexpr careful &operator=(const careful &other) {
    value = other.value;
    is_moved = false;
    return *this;
  }
  constexpr careful &operator=(careful &&other) noexcept {
    value = other.value;
    is_moved = false;
    other.is_moved = true; // If it is this one, it is lost, as in a vector.
    return *this;
  }
  void operator&() const = delete;
  friend constexpr bool operator==(const careful &a, const careful &b) {
    return a.value == b.value && !a.is_moved && !b.is_moved;
  }
  friend constexpr bool operator<(const careful &a, const careful &b) {
    return a.value < b.value;
  }
};

/// What a comparison may give instead of a bool. It turns into one, and nothing
/// else works.
struct answer {
  bool value;
  constexpr operator bool() const { return value; }
  void operator!() const = delete;
  template <class T> void operator&&(T &&) const = delete;
  template <class T> void operator||(T &&) const = delete;
};

/// Another one, which doesn't turn into a bool by itself. An `if` takes it.
struct hint {
  bool value;
  constexpr explicit operator bool() const { return value; }
};

/// A number of elements that isn't a number itself.
struct amount {
  int value;
  constexpr operator int() const { return value; }
};

} // namespace kinds

#endif

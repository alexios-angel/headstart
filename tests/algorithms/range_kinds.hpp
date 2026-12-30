#ifndef HEADSTART_TESTS_ALGORITHMS_RANGE_KINDS_HPP
#define HEADSTART_TESTS_ALGORITHMS_RANGE_KINDS_HPP

/// \file
/// Ranges that can do no more than the algorithms of std::ranges ask for: their
/// end isn't an iterator, or their iterator can't be copied.

#include "algorithms/kinds.hpp"

#include <headstart/algorithm.hpp>

#include <compare>

namespace kinds {

/// An iterator that nobody can copy, so its elements are read only once.
template <class T> struct once {
  using iterator_concept = hs::input_iterator_tag;
  using value_type = hs::remove_cv_t<T>;
  using difference_type = hs::ptrdiff_t;

  T *at;

  constexpr explicit once(T *begin) : at(begin) {}
  constexpr once(once &&) = default;
  constexpr once &operator=(once &&) = default;
  constexpr T &operator*() const { return *at; }
  constexpr once &operator++() {
    ++at;
    return *this;
  }
  constexpr void operator++(int) { ++at; }
};
template <class T> constexpr T *place(const once<T> &it) { return it.at; }

/// A place to write to that nobody can copy, and nobody can read from.
template <class T> struct sink {
  struct slot {
    T *at;
    template <class U>
      requires hs::assignable_from<T &, U>
    constexpr const slot &operator=(U &&value) const {
      *at = static_cast<U &&>(value);
      return *this;
    }
  };
  using difference_type = hs::ptrdiff_t;

  T *at;

  constexpr explicit sink(T *begin) : at(begin) {}
  constexpr sink(sink &&) = default;
  constexpr sink &operator=(sink &&) = default;
  constexpr slot operator*() const { return {at}; }
  constexpr sink &operator++() {
    ++at;
    return *this;
  }
  constexpr sink operator++(int) { return sink(at++); }
};
template <class T> constexpr T *place(const sink<T> &it) { return it.at; }

/// An end that is no iterator, and doesn't say how far away it is.
template <class T> struct stop {
  T *at = nullptr;
  template <class It>
    requires requires(const It &it) { kinds::place(it); }
  friend constexpr bool operator==(const It &it, const stop &end) {
    return kinds::place(it) == end.at;
  }
};

/// A range of two ends. One that can be read only once gives its beginning
/// away.
template <class It, class S> struct part {
  It first;
  S last;
  constexpr It begin() { return static_cast<It &&>(first); }
  constexpr S end() const { return last; }
};

/// Calls a test with an array as a range of each kind that can do at least as
/// much as this one, with an iterator as its end and with a `stop`.
template <level Least, class T, hs::size_t N, class Test>
constexpr void each_range(T (&array)[N], Test test) {
  T *const end = array + N;
  kinds::each<Least>([&](auto make) {
    using It = decltype(make(end));
    test(part<It, It>{make(array + 0), make(end)});
    test(part<It, stop<T>>{make(array + 0), stop<T>{end}});
  });
  if constexpr (Least == level::input) {
    test(part<once<T>, stop<T>>{once<T>(array), stop<T>{end}});
  }
}
/// The same with two arrays. The second one is a range of the weakest kind
/// while the first one goes through all kinds, and then the other way round.
template <level LeastA, level LeastB, class T, hs::size_t N, class U,
          hs::size_t M, class Test>
constexpr void each_two(T (&a)[N], U (&b)[M], Test test) {
  using tag_a =
      hs::conditional_t<LeastA == level::input, hs::input_iterator_tag,
                        hs::forward_iterator_tag>;
  using tag_b =
      hs::conditional_t<LeastB == level::input, hs::input_iterator_tag,
                        hs::forward_iterator_tag>;
  kinds::each_range<LeastA>(a, [&](auto &&r) {
    test(r, part<walker<U, tag_b>, stop<U>>{{b}, {b + M}});
  });
  kinds::each_range<LeastB>(b, [&](auto &&r) {
    test(part<walker<T, tag_a>, stop<T>>{{a}, {a + N}}, r);
  });
  test(a, b);
}

/// A number with a name, to be found by either of them.
struct item {
  int key;
  char name;
  constexpr int negative() const { return -key; }
};

/// Two arrays as one range. What its iterator gives is a pair of places that is
/// made for each look, as that of a zip_view.
template <class A, class B> struct twins {
  struct both {
    A a;
    B b;
  };
  struct slot {
    A *a;
    B *b;
    constexpr slot(A *left, B *right) : a(left), b(right) {}
    constexpr slot(const slot &) = default;
    constexpr const slot &operator=(const slot &other) const {
      *a = *other.a;
      *b = *other.b;
      return *this;
    }
    constexpr const slot &operator=(const both &other) const {
      *a = other.a;
      *b = other.b;
      return *this;
    }
    constexpr operator both() const { return {*a, *b}; }
  };
  friend constexpr bool operator==(const both &x, const both &y) {
    return x.a == y.a;
  }
  friend constexpr auto operator<=>(const both &x, const both &y) {
    return x.a <=> y.a;
  }

  struct iterator {
    using value_type = both;
    using difference_type = hs::ptrdiff_t;

    A *a = nullptr;
    B *b = nullptr;

    constexpr slot operator*() const { return {a, b}; }
    constexpr slot operator[](difference_type n) const {
      return {a + n, b + n};
    }
    constexpr iterator &operator+=(difference_type n) {
      a += n;
      b += n;
      return *this;
    }
    constexpr iterator &operator-=(difference_type n) { return *this += -n; }
    constexpr iterator &operator++() { return *this += 1; }
    constexpr iterator &operator--() { return *this += -1; }
    constexpr iterator operator++(int) {
      const iterator old = *this;
      *this += 1;
      return old;
    }
    constexpr iterator operator--(int) {
      const iterator old = *this;
      *this += -1;
      return old;
    }
    friend constexpr iterator operator+(iterator it, difference_type n) {
      return it += n;
    }
    friend constexpr iterator operator+(difference_type n, iterator it) {
      return it += n;
    }
    friend constexpr iterator operator-(iterator it, difference_type n) {
      return it -= n;
    }
    friend constexpr difference_type operator-(const iterator &x,
                                               const iterator &y) {
      return x.a - y.a;
    }
    friend constexpr bool operator==(const iterator &x, const iterator &y) {
      return x.a == y.a;
    }
    friend constexpr auto operator<=>(const iterator &x, const iterator &y) {
      return x.a <=> y.a;
    }
  };

  A *a;
  B *b;
  hs::ptrdiff_t count;
  constexpr iterator begin() const { return {a, b}; }
  constexpr iterator end() const { return {a + count, b + count}; }
};

/// Counts up where there is no array. It names no tag, so only its operators
/// tell what it can do. Somebody may want to know how often it moves.
struct counter {
  using value_type = int;
  using difference_type = hs::ptrdiff_t;

  int now = 0;
  int *moves = nullptr;

  constexpr int operator*() const { return now; }
  constexpr int operator[](difference_type n) const { return *(*this + n); }
  constexpr counter &operator+=(difference_type n) {
    now += static_cast<int>(n);
    if (moves != nullptr) {
      ++*moves;
    }
    return *this;
  }
  constexpr counter &operator-=(difference_type n) { return *this += -n; }
  constexpr counter &operator++() { return *this += 1; }
  constexpr counter &operator--() { return *this += -1; }
  constexpr counter operator++(int) {
    const counter old = *this;
    *this += 1;
    return old;
  }
  constexpr counter operator--(int) {
    const counter old = *this;
    *this += -1;
    return old;
  }
  friend constexpr counter operator+(counter it, difference_type n) {
    return it += n;
  }
  friend constexpr counter operator+(difference_type n, counter it) {
    return it += n;
  }
  friend constexpr counter operator-(counter it, difference_type n) {
    return it -= n;
  }
  friend constexpr difference_type operator-(const counter &x,
                                             const counter &y) {
    return x.now - y.now;
  }
  constexpr auto operator<=>(const counter &) const = default;
};

/// A number whose iterators move and exchange it in their own way, which
/// leaves a trace. A pointer to it has no such way.
struct traced {
  int value = 0;
  int moves = 0;
  int swaps = 0;
  constexpr traced() = default;
  constexpr traced(int number) : value(number) {}
  friend constexpr bool operator==(const traced &a, const traced &b) {
    return a.value == b.value;
  }
  friend constexpr auto operator<=>(const traced &a, const traced &b) {
    return a.value <=> b.value;
  }
};
template <class Tag> constexpr traced iter_move(const walker<traced, Tag> &it) {
  traced result = *it;
  ++result.moves;
  return result;
}
template <class Tag>
constexpr void iter_swap(const walker<traced, Tag> &a,
                         const walker<traced, Tag> &b) {
  const traced old = *a;
  *a = *b;
  *b = old;
  ++(*a).swaps;
  ++(*b).swaps;
}

/// A range that is gone behind the call that gets it.
using gone = part<int *, stop<int>>;

} // namespace kinds

#endif

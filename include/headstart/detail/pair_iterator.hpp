#ifndef HEADSTART_DETAIL_PAIR_ITERATOR_HPP
#define HEADSTART_DETAIL_PAIR_ITERATOR_HPP

#include "common_type.hpp"
#include "iterator_traits.hpp"
#include "pair.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// An iterator over two containers at once, for flat_map and flat_multimap.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The place of a key and of its value. They are in two containers, so there is
/// no pair in memory that it could lead to, and it gives a pair of references.
/// So for algorithms of C++17 it is only an input iterator.
template <class KeyIt, class ValueIt> class pair_iterator {
public:
  using iterator_concept = std_tag<level::random_access>;
  using iterator_category = std_tag<level::input>;
  using value_type = pair<iter_value<KeyIt>, iter_value<ValueIt>>;
  using difference_type = ptrdiff_t;
  using reference = pair<iter_reference<KeyIt>, iter_reference<ValueIt>>;
  /// Keeps the pair for as long as `it->first` needs it.
  struct pointer {
    reference parts;
    [[nodiscard]] constexpr const reference *operator->() const noexcept {
      return __builtin_addressof(parts);
    }
  };

  constexpr pair_iterator() = default;
  constexpr pair_iterator(KeyIt key, ValueIt value)
      : key_(key), value_(value) {}
  /// One that only reads can be made of one that also writes.
  template <class Other, enable_if_t<!is_same_v<Other, ValueIt> &&
                                         is_convertible_v<Other, ValueIt>,
                                     int> = 0>
  constexpr pair_iterator(const pair_iterator<KeyIt, Other> &other)
      : key_(other.key()), value_(other.value()) {}

  /// The places in the two containers.
  [[nodiscard]] constexpr const KeyIt &key() const noexcept { return key_; }
  [[nodiscard]] constexpr const ValueIt &value() const noexcept {
    return value_;
  }

  [[nodiscard]] constexpr reference operator*() const {
    return reference(*key_, *value_);
  }
  [[nodiscard]] constexpr pointer operator->() const { return {**this}; }
  [[nodiscard]] constexpr reference operator[](difference_type n) const {
    return *(*this + n);
  }

  constexpr pair_iterator &operator++() {
    ++key_;
    ++value_;
    return *this;
  }
  constexpr pair_iterator operator++(int) {
    const pair_iterator old = *this;
    ++*this;
    return old;
  }
  constexpr pair_iterator &operator--() {
    --key_;
    --value_;
    return *this;
  }
  constexpr pair_iterator operator--(int) {
    const pair_iterator old = *this;
    --*this;
    return old;
  }
  constexpr pair_iterator &operator+=(difference_type n) {
    key_ += n;
    value_ += n;
    return *this;
  }
  constexpr pair_iterator &operator-=(difference_type n) { return *this += -n; }
  [[nodiscard]] constexpr pair_iterator operator+(difference_type n) const {
    return pair_iterator(key_ + n, value_ + n);
  }
  [[nodiscard]] friend constexpr pair_iterator
  operator+(difference_type n, const pair_iterator &it) {
    return it + n;
  }
  [[nodiscard]] constexpr pair_iterator operator-(difference_type n) const {
    return *this + -n;
  }

private:
  KeyIt key_ = KeyIt();
  ValueIt value_ = ValueIt();
};

// The keys alone say where they are.
template <class KeyIt, class A, class B>
[[nodiscard]] constexpr ptrdiff_t operator-(const pair_iterator<KeyIt, A> &a,
                                            const pair_iterator<KeyIt, B> &b) {
  return a.key() - b.key();
}
template <class KeyIt, class A, class B>
[[nodiscard]] constexpr bool operator==(const pair_iterator<KeyIt, A> &a,
                                        const pair_iterator<KeyIt, B> &b) {
  return a.key() == b.key();
}
template <class KeyIt, class A, class B>
[[nodiscard]] constexpr bool operator<(const pair_iterator<KeyIt, A> &a,
                                       const pair_iterator<KeyIt, B> &b) {
  return a.key() < b.key();
}
HEADSTART_MIXED_RELATIONS(pair_iterator);
#if HEADSTART_CONCEPTS && HEADSTART_SPACESHIP
template <class KeyIt, class A, class B>
[[nodiscard]] constexpr auto operator<=>(const pair_iterator<KeyIt, A> &a,
                                         const pair_iterator<KeyIt, B> &b)
    -> three_way_of<KeyIt, KeyIt> {
  return a.key() <=> b.key();
}
#endif

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#if HEADSTART_CONCEPTS
// A concept for iterators asks what a pair of references has in common with a
// pair of values: a pair of what their parts have in common. The ranges of std
// ask in std.
HEADSTART_BEGIN_STD
template <class, class, template <class> class, template <class> class>
struct basic_common_reference;
HEADSTART_END_STD

namespace headstart {
inline namespace HEADSTART_ABI {
template <class T, class U, class V, class W, template <class> class Like,
          template <class> class LikeOther>
  requires requires {
    typename common_reference_t<Like<T>, LikeOther<V>>;
    typename common_reference_t<Like<U>, LikeOther<W>>;
  }
struct basic_common_reference<pair<T, U>, pair<V, W>, Like, LikeOther> {
  using type = pair<common_reference_t<Like<T>, LikeOther<V>>,
                    common_reference_t<Like<U>, LikeOther<W>>>;
};
} // namespace HEADSTART_ABI
} // namespace headstart

HEADSTART_BEGIN_STD
template <class T, class U, class V, class W, template <class> class Like,
          template <class> class LikeOther>
struct basic_common_reference<headstart::pair<T, U>, headstart::pair<V, W>,
                              Like, LikeOther>
    : headstart::basic_common_reference<
          headstart::pair<T, U>, headstart::pair<V, W>, Like, LikeOther> {};
HEADSTART_END_STD
#endif

#endif

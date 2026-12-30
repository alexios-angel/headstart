#ifndef HEADSTART_DETAIL_REVERSE_ITERATOR_HPP
#define HEADSTART_DETAIL_REVERSE_ITERATOR_HPP

#include "iterator_traits.hpp"
#include "relations.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// An iterator that goes from the back to the front.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Goes the other way through the same elements. It refers to the element
/// before base(), so that the end of a range becomes its beginning.
template <class It> class reverse_iterator {
public:
  using iterator_type = It;
  using iterator_category = detail::std_tag<detail::level_of<It>>;
  using value_type = detail::iter_value<It>;
  using difference_type = detail::iter_difference<It>;
  using pointer = typename iterator_traits<It>::pointer;
  using reference = detail::iter_reference<It>;

  constexpr reverse_iterator() : current() {}
  constexpr explicit reverse_iterator(It it)
      : current(static_cast<It &&>(it)) {}
  template <class Other, enable_if_t<!is_same_v<Other, It> &&
                                         is_convertible_v<const Other &, It>,
                                     int> = 0>
  constexpr reverse_iterator(const reverse_iterator<Other> &other)
      : current(other.base()) {}
  template <class Other, enable_if_t<!is_same_v<Other, It> &&
                                         is_convertible_v<const Other &, It> &&
                                         __is_assignable(It &, const Other &),
                                     int> = 0>
  constexpr reverse_iterator &operator=(const reverse_iterator<Other> &other) {
    current = other.base();
    return *this;
  }

  [[nodiscard]] constexpr It base() const { return current; }
  [[nodiscard]] constexpr reference operator*() const {
    It it = current;
    return *--it;
  }
  [[nodiscard]] constexpr pointer operator->() const {
    It it = current;
    --it;
    if constexpr (detail::is_plain_pointer<It>) {
      return it;
    } else {
      return it.operator->();
    }
  }
  [[nodiscard]] constexpr reference operator[](difference_type n) const {
    return current[static_cast<difference_type>(-n - 1)];
  }

  constexpr reverse_iterator &operator++() {
    --current;
    return *this;
  }
  constexpr reverse_iterator operator++(int) {
    reverse_iterator old = *this;
    --current;
    return old;
  }
  constexpr reverse_iterator &operator--() {
    ++current;
    return *this;
  }
  constexpr reverse_iterator operator--(int) {
    reverse_iterator old = *this;
    ++current;
    return old;
  }
  constexpr reverse_iterator &operator+=(difference_type n) {
    current -= n;
    return *this;
  }
  constexpr reverse_iterator &operator-=(difference_type n) {
    current += n;
    return *this;
  }
  [[nodiscard]] constexpr reverse_iterator operator+(difference_type n) const {
    return reverse_iterator(current - n);
  }
  [[nodiscard]] constexpr reverse_iterator operator-(difference_type n) const {
    return reverse_iterator(current + n);
  }

protected:
  It current; // The name is part of the standard.
};

template <class It>
[[nodiscard]] constexpr reverse_iterator<It>
operator+(typename reverse_iterator<It>::difference_type n,
          const reverse_iterator<It> &it) {
  return it + n;
}
template <class It, class Other>
[[nodiscard]] constexpr auto operator-(const reverse_iterator<It> &a,
                                       const reverse_iterator<Other> &b)
    -> decltype(b.base() - a.base()) {
  return b.base() - a.base();
}

// The order is the other way round, too.
// NOLINTBEGIN(bugprone-macro-parentheses)
#define HEADSTART_REVERSE_RELATION(sign, opposite)                             \
  template <class It, class Other>                                             \
  [[nodiscard]] constexpr auto operator sign(const reverse_iterator<It> &a,    \
                                             const reverse_iterator<Other> &b) \
      ->decltype(detail::truth(a.base() opposite b.base())) {                  \
    return detail::truth(a.base() opposite b.base());                          \
  }
HEADSTART_REVERSE_RELATION(==, ==)
HEADSTART_REVERSE_RELATION(!=, !=)
HEADSTART_REVERSE_RELATION(<, >)
HEADSTART_REVERSE_RELATION(>, <)
HEADSTART_REVERSE_RELATION(<=, >=)
HEADSTART_REVERSE_RELATION(>=, <=)
// NOLINTEND(bugprone-macro-parentheses)
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
template <class It, class Other>
  requires detail::three_way<Other, It>
[[nodiscard]] constexpr auto operator<=>(const reverse_iterator<It> &a,
                                         const reverse_iterator<Other> &b)
    -> decltype(b.base() <=> a.base()) {
  return b.base() <=> a.base();
}
#endif

template <class It, class... Never>
[[nodiscard]] constexpr reverse_iterator<It>
make_reverse_iterator(It it, detail::never<Never>...) {
  return reverse_iterator<It>(static_cast<It &&>(it));
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

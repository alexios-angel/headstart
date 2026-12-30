#ifndef HEADSTART_DETAIL_INSERT_ITERATORS_HPP
#define HEADSTART_DETAIL_INSERT_ITERATORS_HPP

#include "iterator_traits.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Iterators that put a new element into a container for each value that is
/// written to them.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
/// What the three of them have in common. An assignment is all that counts, so
/// *it and ++it give the iterator itself.
struct inserting {
  using iterator_category = std::output_iterator_tag;
  using value_type = void;
#if HEADSTART_STANDARD > 201703L
  using difference_type = ptrdiff_t;
#else
  using difference_type = void;
#endif
  using pointer = void;
  using reference = void;
};
} // namespace detail

/// Calls push_back() of a container.
template <class Container>
class back_insert_iterator : public detail::inserting {
public:
  using container_type = Container;

  constexpr explicit back_insert_iterator(Container &c)
      : container(__builtin_addressof(c)) {}
  constexpr back_insert_iterator &
  operator=(const typename Container::value_type &value) {
    container->push_back(value);
    return *this;
  }
  constexpr back_insert_iterator &
  operator=(typename Container::value_type &&value) {
    container->push_back(static_cast<typename Container::value_type &&>(value));
    return *this;
  }
  [[nodiscard]] constexpr back_insert_iterator &operator*() { return *this; }
  constexpr back_insert_iterator &operator++() { return *this; }
  constexpr back_insert_iterator operator++(int) { return *this; }

protected:
  Container *container; // The name is part of the standard.
};
/// Writes to the end of a container, for example what copy() reads.
template <class Container, class... Never>
[[nodiscard]] constexpr back_insert_iterator<Container>
back_inserter(Container &c, detail::never<Never>...) {
  return back_insert_iterator<Container>(c);
}

/// Calls push_front() of a container, which turns the values round.
template <class Container>
class front_insert_iterator : public detail::inserting {
public:
  using container_type = Container;

  constexpr explicit front_insert_iterator(Container &c)
      : container(__builtin_addressof(c)) {}
  constexpr front_insert_iterator &
  operator=(const typename Container::value_type &value) {
    container->push_front(value);
    return *this;
  }
  constexpr front_insert_iterator &
  operator=(typename Container::value_type &&value) {
    container->push_front(
        static_cast<typename Container::value_type &&>(value));
    return *this;
  }
  [[nodiscard]] constexpr front_insert_iterator &operator*() { return *this; }
  constexpr front_insert_iterator &operator++() { return *this; }
  constexpr front_insert_iterator operator++(int) { return *this; }

protected:
  Container *container;
};
/// Writes to the front of a container, for example what copy() reads.
template <class Container, class... Never>
[[nodiscard]] constexpr front_insert_iterator<Container>
front_inserter(Container &c, detail::never<Never>...) {
  return front_insert_iterator<Container>(c);
}

/// Calls insert() of a container, each time behind the element before.
template <class Container> class insert_iterator : public detail::inserting {
  using place = decltype(declval<Container &>().begin());

public:
  using container_type = Container;

  constexpr insert_iterator(Container &c, place it)
      : container(__builtin_addressof(c)), iter(it) {}
  constexpr insert_iterator &
  operator=(const typename Container::value_type &value) {
    iter = container->insert(iter, value);
    ++iter;
    return *this;
  }
  constexpr insert_iterator &operator=(typename Container::value_type &&value) {
    iter = container->insert(
        iter, static_cast<typename Container::value_type &&>(value));
    ++iter;
    return *this;
  }
  [[nodiscard]] constexpr insert_iterator &operator*() { return *this; }
  constexpr insert_iterator &operator++() { return *this; }
  constexpr insert_iterator &operator++(int) { return *this; }

protected:
  Container *container;
  place iter;
};
template <class Container, class... Never>
[[nodiscard]] constexpr insert_iterator<Container>
inserter(Container &c, decltype(declval<Container &>().begin()) it,
         detail::never<Never>...) {
  return insert_iterator<Container>(c, it);
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

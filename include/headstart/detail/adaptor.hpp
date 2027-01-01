#ifndef HEADSTART_DETAIL_ADAPTOR_HPP
#define HEADSTART_DETAIL_ADAPTOR_HPP

#include "container_arguments.hpp"
#include "from_range.hpp"
#include "relations.hpp"
#include "swap.hpp"
#include "uses_allocator.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What `stack`, `queue` and `priority_queue` have in common: they keep their
/// elements in a container and offer only some of its functions.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

template <class Container, class Alloc>
using if_uses = enable_if_t<uses_allocator_v<Container, Alloc>, int>;

template <class Container, class Range, class = void>
inline constexpr bool appends_range = false;
template <class Container, class Range>
inline constexpr bool appends_range<
    Container, Range,
    void_t<decltype(declval<Container &>().append_range(declval<Range>()))>> =
    true;
/// Adds the elements of a range to a container, one by one if it knows no
/// better way.
template <class Container, class Range>
constexpr void append_to(Container &to, Range &&range) {
  if constexpr (appends_range<Container, Range>) {
    to.append_range(static_cast<Range &&>(range));
  } else {
    auto last = headstart::end(range);
    for (auto it = headstart::begin(range); it != last; ++it) {
      to.push_back(*it);
    }
  }
}
/// A container with the elements of a range.
template <class Container, class Range, class... Alloc>
constexpr Container container_of(Range &&range, const Alloc &...alloc) {
  if constexpr (is_constructible_v<Container, from_range_t, Range,
                                   const Alloc &...>) {
    return Container(from_range, static_cast<Range &&>(range), alloc...);
  } else {
    Container made(alloc...);
    detail::append_to(made, static_cast<Range &&>(range));
    return made;
  }
}

/// The container, and all ways to make it.
template <class T, class Container> class adaptor {
public:
  using value_type = typename Container::value_type;
  using reference = typename Container::reference;
  using const_reference = typename Container::const_reference;
  using size_type = typename Container::size_type;
  using container_type = Container;

  template <class C = Container, if_begin<C> = 0> constexpr adaptor() : c() {}
  explicit constexpr adaptor(const Container &from) : c(from) {}
  explicit constexpr adaptor(Container &&from)
      : c(static_cast<Container &&>(from)) {}
  /// Copies of the elements from the first to the last.
  template <class From, if_reads<From> = 0>
  constexpr adaptor(From first, From last) : c(first, last) {}
  /// Copies of the elements of a range.
  template <class Range, if_range_of<Range, T> = 0>
  constexpr adaptor(from_range_t /*tag*/, Range &&range)
      : c(detail::container_of<Container>(static_cast<Range &&>(range))) {}

  // The same with an allocator for the container.
  template <class Alloc, if_uses<Container, Alloc> = 0>
  explicit constexpr adaptor(const Alloc &alloc) : c(alloc) {}
  template <class Alloc, if_uses<Container, Alloc> = 0>
  constexpr adaptor(const Container &from, const Alloc &alloc)
      : c(from, alloc) {}
  template <class Alloc, if_uses<Container, Alloc> = 0>
  constexpr adaptor(Container &&from, const Alloc &alloc)
      : c(static_cast<Container &&>(from), alloc) {}
  template <class Alloc, if_uses<Container, Alloc> = 0>
  constexpr adaptor(const adaptor &other, const Alloc &alloc)
      : c(other.c, alloc) {}
  template <class Alloc, if_uses<Container, Alloc> = 0>
  constexpr adaptor(adaptor &&other, const Alloc &alloc)
      : c(static_cast<Container &&>(other.c), alloc) {}
  template <class From, class Alloc, if_reads<From> = 0,
            if_uses<Container, Alloc> = 0>
  constexpr adaptor(From first, From last, const Alloc &alloc)
      : c(first, last, alloc) {}
  template <class Range, class Alloc, if_range_of<Range, T> = 0,
            if_uses<Container, Alloc> = 0>
  constexpr adaptor(from_range_t /*tag*/, Range &&range, const Alloc &alloc)
      : c(detail::container_of<Container>(static_cast<Range &&>(range),
                                          alloc)) {}

  /// Whether there is no element.
  [[nodiscard]] constexpr bool empty() const { return c.empty(); }
  /// How many elements there are.
  [[nodiscard]] constexpr size_type size() const { return c.size(); }

protected:
  Container c; ///< Named by the standard, for classes that inherit from this.
};

/// What `stack` and `queue` have in common. `Self` is one of them.
template <class Self, class T, class Container>
class line : public adaptor<T, Container> {
  using base = adaptor<T, Container>;

public:
  using base::base;
  using typename base::value_type;

  /// Adds an element behind the last one.
  constexpr void push(const value_type &value) { this->c.push_back(value); }
  constexpr void push(value_type &&value) {
    this->c.push_back(static_cast<value_type &&>(value));
  }
  /// Adds the elements of a range in their order.
  template <class Range, if_range_of<Range, T> = 0>
  constexpr void push_range(Range &&range) {
    detail::append_to(this->c, static_cast<Range &&>(range));
  }
  /// Makes an element of these arguments behind the last one.
  template <class... Args> constexpr decltype(auto) emplace(Args &&...args) {
    return this->c.emplace_back(static_cast<Args &&>(args)...);
  }

  constexpr void swap(Self &other) noexcept(is_nothrow_swappable_v<Container>) {
    detail::swap_values(this->c, other.c);
  }

  [[nodiscard]] friend constexpr bool operator==(const line &a, const line &b) {
    return a.c == b.c;
  }
  [[nodiscard]] friend constexpr bool operator!=(const line &a, const line &b) {
    return a.c != b.c;
  }
  [[nodiscard]] friend constexpr bool operator<(const line &a, const line &b) {
    return a.c < b.c;
  }
  [[nodiscard]] friend constexpr bool operator>(const line &a, const line &b) {
    return a.c > b.c;
  }
  [[nodiscard]] friend constexpr bool operator<=(const line &a, const line &b) {
    return a.c <= b.c;
  }
  [[nodiscard]] friend constexpr bool operator>=(const line &a, const line &b) {
    return a.c >= b.c;
  }
#if HEADSTART_CONCEPTS && HEADSTART_SPACESHIP
  /// A template, so that a container without <=> is no error.
  template <class Same>
  [[nodiscard]] friend constexpr auto operator<=>(const line &a,
                                                  const line<Self, T, Same> &b)
      -> three_way_of<Same, Same> {
    return a.c <=> b.c;
  }
#endif
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

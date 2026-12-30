#ifndef HEADSTART_STACK_HPP
#define HEADSTART_STACK_HPP

#include "deque.hpp"
#include "detail/adaptor.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The header <stack>: elements of which only the last one can be reached.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Elements of which only the last one can be reached.
///
///     hs::stack<int> open;
///     open.push(1);
///     open.push(2);
///     open.top(); // 2
///
/// They are in a container that has back(), push_back() and pop_back().
template <class T, class Container = deque<T>>
class stack : public detail::line<stack<T, Container>, T, Container> {
  using base = detail::line<stack, T, Container>;
  template <class, class, class> friend class detail::line;

public:
  using base::base;
  using typename base::const_reference;
  using typename base::reference;

  /// The element that came last. There has to be one.
  [[nodiscard]] constexpr reference top() { return this->c.back(); }
  [[nodiscard]] constexpr const_reference top() const { return this->c.back(); }
  /// Takes the element away that came last.
  constexpr void pop() { this->c.pop_back(); }
};

template <class Container, detail::if_no_allocator<Container> = 0>
stack(Container) -> stack<typename Container::value_type, Container>;
template <class From, detail::if_reads<From> = 0>
stack(From, From) -> stack<detail::iter_value<From>>;
template <class Range>
stack(from_range_t, Range &&) -> stack<detail::range_value<Range>>;
template <class Container, class Alloc, detail::if_no_allocator<Container> = 0,
          detail::if_uses<Container, Alloc> = 0>
stack(Container, Alloc) -> stack<typename Container::value_type, Container>;
template <class T, class Container, class Alloc,
          detail::if_uses<Container, Alloc> = 0>
stack(stack<T, Container>, Alloc) -> stack<T, Container>;
template <class From, class Alloc, detail::if_reads<From> = 0,
          detail::if_allocator<Alloc> = 0>
stack(From, From, Alloc)
    -> stack<detail::iter_value<From>, deque<detail::iter_value<From>, Alloc>>;
template <class Range, class Alloc, detail::if_allocator<Alloc> = 0>
stack(from_range_t, Range &&, Alloc)
    -> stack<detail::range_value<Range>,
             deque<detail::range_value<Range>, Alloc>>;

/// Exchanges the elements of two stacks.
template <class T, class Container,
          enable_if_t<is_swappable_v<Container>, int> = 0>
constexpr void swap(stack<T, Container> &a,
                    stack<T, Container> &b) noexcept(noexcept(a.swap(b))) {
  a.swap(b);
}

template <class T, class Container, class Alloc>
struct uses_allocator<stack<T, Container>, Alloc>
    : uses_allocator<Container, Alloc>::type {};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

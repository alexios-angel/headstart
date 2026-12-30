#ifndef HEADSTART_QUEUE_HPP
#define HEADSTART_QUEUE_HPP

#include "deque.hpp"
#include "detail/adaptor.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The header <queue>: elements that leave in the order in which they came.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Elements that leave in the order in which they came.
///
///     hs::queue<int> line;
///     line.push(1);
///     line.push(2);
///     line.front(); // 1
///
/// They are in a container that has front(), back(), push_back() and
/// pop_front().
template <class T, class Container = deque<T>>
class queue : public detail::line<queue<T, Container>, T, Container> {
  using base = detail::line<queue, T, Container>;
  template <class, class, class> friend class detail::line;

public:
  using base::base;
  using typename base::const_reference;
  using typename base::reference;

  /// The element that came first. There has to be one.
  [[nodiscard]] constexpr reference front() { return this->c.front(); }
  [[nodiscard]] constexpr const_reference front() const {
    return this->c.front();
  }
  /// The element that came last. There has to be one.
  [[nodiscard]] constexpr reference back() { return this->c.back(); }
  [[nodiscard]] constexpr const_reference back() const {
    return this->c.back();
  }
  /// Takes the element away that came first.
  constexpr void pop() { this->c.pop_front(); }
};

template <class Container, detail::if_no_allocator<Container> = 0>
queue(Container) -> queue<typename Container::value_type, Container>;
template <class From, detail::if_reads<From> = 0>
queue(From, From) -> queue<detail::iter_value<From>>;
template <class Range>
queue(from_range_t, Range &&) -> queue<detail::range_value<Range>>;
template <class Container, class Alloc, detail::if_no_allocator<Container> = 0,
          detail::if_uses<Container, Alloc> = 0>
queue(Container, Alloc) -> queue<typename Container::value_type, Container>;
template <class T, class Container, class Alloc,
          detail::if_uses<Container, Alloc> = 0>
queue(queue<T, Container>, Alloc) -> queue<T, Container>;
template <class From, class Alloc, detail::if_reads<From> = 0,
          detail::if_allocator<Alloc> = 0>
queue(From, From, Alloc)
    -> queue<detail::iter_value<From>, deque<detail::iter_value<From>, Alloc>>;
template <class Range, class Alloc, detail::if_allocator<Alloc> = 0>
queue(from_range_t, Range &&, Alloc)
    -> queue<detail::range_value<Range>,
             deque<detail::range_value<Range>, Alloc>>;

/// Exchanges the elements of two queues.
template <class T, class Container,
          enable_if_t<is_swappable_v<Container>, int> = 0>
constexpr void swap(queue<T, Container> &a,
                    queue<T, Container> &b) noexcept(noexcept(a.swap(b))) {
  a.swap(b);
}

template <class T, class Container, class Alloc>
struct uses_allocator<queue<T, Container>, Alloc>
    : uses_allocator<Container, Alloc>::type {};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

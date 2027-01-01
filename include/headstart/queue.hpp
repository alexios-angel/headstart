#ifndef HEADSTART_QUEUE_HPP
#define HEADSTART_QUEUE_HPP

#include "deque.hpp"
#include "detail/adaptor.hpp"
#include "detail/heap.hpp"
#include "detail/operations.hpp"
#include "vector.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The header <queue>: elements that leave in the order in which they came, or
/// the largest one first.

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

/// Elements of which the largest one leaves first. Another comparison than
/// `less` makes it another one:
///
///     hs::priority_queue<int, hs::vector<int>, hs::greater<>> smallest_first;
///
/// They are in a container that has front(), push_back(), pop_back() and random
/// access. It is a heap, see detail/heap.hpp.
template <class T, class Container = vector<T>,
          class Compare = less<typename Container::value_type>>
class priority_queue : public detail::adaptor<T, Container> {
  using base = detail::adaptor<T, Container>;
  template <class Alloc> using if_uses = detail::if_uses<Container, Alloc>;

public:
  using typename base::const_reference;
  using typename base::value_type;
  using value_compare = Compare;

  template <class C = Compare, detail::if_begin<Container, C> = 0>
  constexpr priority_queue() : comp() {}
  explicit constexpr priority_queue(const Compare &compare) : comp(compare) {}
  /// Takes elements in any order.
  constexpr priority_queue(const Compare &compare, const Container &from)
      : base(from), comp(compare) {
    make_heap();
  }
  constexpr priority_queue(const Compare &compare, Container &&from)
      : base(static_cast<Container &&>(from)), comp(compare) {
    make_heap();
  }
  template <class From, detail::if_reads<From> = 0>
  constexpr priority_queue(From first, From last,
                           const Compare &compare = Compare())
      : base(first, last), comp(compare) {
    make_heap();
  }
  /// Takes the elements of a container and of a range.
  template <class From, detail::if_reads<From> = 0>
  constexpr priority_queue(From first, From last, const Compare &compare,
                           const Container &from)
      : base(from), comp(compare) {
    append(first, last);
  }
  template <class From, detail::if_reads<From> = 0>
  constexpr priority_queue(From first, From last, const Compare &compare,
                           Container &&from)
      : base(static_cast<Container &&>(from)), comp(compare) {
    append(first, last);
  }
  template <class Range, detail::if_range_of<Range, T> = 0>
  constexpr priority_queue(from_range_t tag, Range &&range,
                           const Compare &compare = Compare())
      : base(tag, static_cast<Range &&>(range)), comp(compare) {
    make_heap();
  }

  // The same with an allocator for the container.
  template <class Alloc, if_uses<Alloc> = 0>
  explicit constexpr priority_queue(const Alloc &alloc) : base(alloc), comp() {}
  template <class Alloc, if_uses<Alloc> = 0>
  constexpr priority_queue(const Compare &compare, const Alloc &alloc)
      : base(alloc), comp(compare) {}
  template <class Alloc, if_uses<Alloc> = 0>
  constexpr priority_queue(const Compare &compare, const Container &from,
                           const Alloc &alloc)
      : base(from, alloc), comp(compare) {
    make_heap();
  }
  template <class Alloc, if_uses<Alloc> = 0>
  constexpr priority_queue(const Compare &compare, Container &&from,
                           const Alloc &alloc)
      : base(static_cast<Container &&>(from), alloc), comp(compare) {
    make_heap();
  }
  template <class Alloc, if_uses<Alloc> = 0>
  constexpr priority_queue(const priority_queue &other, const Alloc &alloc)
      : base(other, alloc), comp(other.comp) {}
  template <class Alloc, if_uses<Alloc> = 0>
  constexpr priority_queue(priority_queue &&other, const Alloc &alloc)
      : base(static_cast<base &&>(other), alloc),
        comp(static_cast<Compare &&>(other.comp)) {}
  template <class From, class Alloc, detail::if_reads<From> = 0,
            if_uses<Alloc> = 0>
  constexpr priority_queue(From first, From last, const Alloc &alloc)
      : base(first, last, alloc), comp() {
    make_heap();
  }
  template <class From, class Alloc, detail::if_reads<From> = 0,
            if_uses<Alloc> = 0>
  constexpr priority_queue(From first, From last, const Compare &compare,
                           const Alloc &alloc)
      : base(first, last, alloc), comp(compare) {
    make_heap();
  }
  template <class From, class Alloc, detail::if_reads<From> = 0,
            if_uses<Alloc> = 0>
  constexpr priority_queue(From first, From last, const Compare &compare,
                           const Container &from, const Alloc &alloc)
      : base(from, alloc), comp(compare) {
    append(first, last);
  }
  template <class From, class Alloc, detail::if_reads<From> = 0,
            if_uses<Alloc> = 0>
  constexpr priority_queue(From first, From last, const Compare &compare,
                           Container &&from, const Alloc &alloc)
      : base(static_cast<Container &&>(from), alloc), comp(compare) {
    append(first, last);
  }
  template <class Range, class Alloc, detail::if_range_of<Range, T> = 0,
            if_uses<Alloc> = 0>
  constexpr priority_queue(from_range_t tag, Range &&range,
                           const Compare &compare, const Alloc &alloc)
      : base(tag, static_cast<Range &&>(range), alloc), comp(compare) {
    make_heap();
  }
  template <class Range, class Alloc, detail::if_range_of<Range, T> = 0,
            if_uses<Alloc> = 0>
  constexpr priority_queue(from_range_t tag, Range &&range, const Alloc &alloc)
      : base(tag, static_cast<Range &&>(range), alloc), comp() {
    make_heap();
  }

  /// The largest element. There has to be one.
  [[nodiscard]] constexpr const_reference top() const {
    return this->c.front();
  }
  /// Adds an element.
  constexpr void push(const value_type &value) {
    this->c.push_back(value);
    lift_last();
  }
  constexpr void push(value_type &&value) {
    this->c.push_back(static_cast<value_type &&>(value));
    lift_last();
  }
  /// Adds the elements of a range.
  template <class Range, detail::if_range_of<Range, T> = 0>
  constexpr void push_range(Range &&range) {
    detail::append_to(this->c, static_cast<Range &&>(range));
    make_heap();
  }
  /// Makes an element of these arguments.
  template <class... Args> constexpr void emplace(Args &&...args) {
    this->c.emplace_back(static_cast<Args &&>(args)...);
    lift_last();
  }
  /// Takes the largest element away.
  constexpr void pop() {
    headstart::pop_heap(this->c.begin(), this->c.end(), comp);
    this->c.pop_back();
  }

  constexpr void
  swap(priority_queue &other) noexcept(is_nothrow_swappable_v<Container> &&
                                       is_nothrow_swappable_v<Compare>) {
    detail::swap_values(this->c, other.c);
    detail::swap_values(comp, other.comp);
  }

protected:
  HEADSTART_NO_UNIQUE_ADDRESS Compare comp; ///< Named by the standard, too.

private:
  constexpr void lift_last() {
    headstart::push_heap(this->c.begin(), this->c.end(), comp);
  }
  constexpr void make_heap() {
    headstart::make_heap(this->c.begin(), this->c.end(), comp);
  }
  template <class From> constexpr void append(From first, From last) {
    this->c.insert(this->c.end(), first, last);
    make_heap();
  }
};

template <class Compare, class Container,
          detail::if_no_allocator<Compare, Container> = 0>
priority_queue(Compare, Container)
    -> priority_queue<typename Container::value_type, Container, Compare>;
template <class From, class Compare = less<detail::iter_value<From>>,
          class Container = vector<detail::iter_value<From>>,
          detail::if_reads<From> = 0,
          detail::if_no_allocator<Compare, Container> = 0>
priority_queue(From, From, Compare = Compare(), Container = Container())
    -> priority_queue<detail::iter_value<From>, Container, Compare>;
template <class Range, class Compare = less<detail::range_value<Range>>,
          detail::if_no_allocator<Compare> = 0>
priority_queue(from_range_t, Range &&, Compare = Compare())
    -> priority_queue<detail::range_value<Range>,
                      vector<detail::range_value<Range>>, Compare>;
template <class Compare, class Container, class Alloc,
          detail::if_no_allocator<Compare, Container> = 0,
          detail::if_uses<Container, Alloc> = 0>
priority_queue(Compare, Container, Alloc)
    -> priority_queue<typename Container::value_type, Container, Compare>;
template <class T, class Container, class Compare, class Alloc,
          detail::if_uses<Container, Alloc> = 0>
priority_queue(priority_queue<T, Container, Compare>, Alloc)
    -> priority_queue<T, Container, Compare>;
template <class From, class Alloc, detail::if_reads<From> = 0,
          detail::if_allocator<Alloc> = 0>
priority_queue(From, From, Alloc)
    -> priority_queue<detail::iter_value<From>,
                      vector<detail::iter_value<From>, Alloc>>;
template <class From, class Compare, class Alloc, detail::if_reads<From> = 0,
          detail::if_no_allocator<Compare> = 0, detail::if_allocator<Alloc> = 0>
priority_queue(From, From, Compare, Alloc)
    -> priority_queue<detail::iter_value<From>,
                      vector<detail::iter_value<From>, Alloc>, Compare>;
template <class From, class Compare, class Container, class Alloc,
          detail::if_reads<From> = 0,
          detail::if_no_allocator<Compare, Container> = 0,
          detail::if_uses<Container, Alloc> = 0>
priority_queue(From, From, Compare, Container, Alloc)
    -> priority_queue<typename Container::value_type, Container, Compare>;
template <class Range, class Compare, class Alloc,
          detail::if_no_allocator<Compare> = 0, detail::if_allocator<Alloc> = 0>
priority_queue(from_range_t, Range &&, Compare, Alloc)
    -> priority_queue<detail::range_value<Range>,
                      vector<detail::range_value<Range>, Alloc>, Compare>;
template <class Range, class Alloc, detail::if_allocator<Alloc> = 0>
priority_queue(from_range_t, Range &&, Alloc)
    -> priority_queue<detail::range_value<Range>,
                      vector<detail::range_value<Range>, Alloc>>;

/// Exchanges the elements and the comparisons of two priority queues.
template <
    class T, class Container, class Compare,
    enable_if_t<is_swappable_v<Container> && is_swappable_v<Compare>, int> = 0>
constexpr void
swap(priority_queue<T, Container, Compare> &a,
     priority_queue<T, Container, Compare> &b) noexcept(noexcept(a.swap(b))) {
  a.swap(b);
}

template <class T, class Container, class Compare, class Alloc>
struct uses_allocator<priority_queue<T, Container, Compare>, Alloc>
    : uses_allocator<Container, Alloc>::type {};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

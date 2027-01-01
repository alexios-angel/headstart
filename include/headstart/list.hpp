#ifndef HEADSTART_LIST_HPP
#define HEADSTART_LIST_HPP

#include "detail/allocator.hpp"
#include "detail/from_range.hpp"
#include "detail/front_sequence.hpp"
#include "detail/links.hpp"
#include "detail/node.hpp"
#include "detail/pmr.hpp"
#include "detail/sort_links.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The header <list>: elements in nodes that know their neighbors.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Elements in nodes that know their neighbors.
///
///     hs::list<int> primes{2, 5};
///     primes.insert(primes.begin(), 3);
///     primes.sort();
///
/// An element never moves, also not when it goes to another list. If an element
/// can't be made, the list is as before.
template <class T, class Alloc = allocator<T>>
class list : public detail::front_sequence<detail::sequence<
                 list<T, Alloc>, T, Alloc,
                 detail::node_iterator<detail::list_links, T>,
                 detail::node_iterator<detail::list_links, const T>>> {
  using links = detail::list_links;
  using node = detail::node<links, T>;
  using node_alloc =
      typename allocator_traits<Alloc>::template rebind_alloc<node>;
  using traits = allocator_traits<Alloc>;
  using layers =
      detail::sequence<list, T, Alloc, detail::node_iterator<links, T>,
                       detail::node_iterator<links, const T>>;
  template <class, class, class, class, class> friend class detail::container;
  template <class, class, class, class, class> friend class detail::sequence;
  template <class> friend class detail::front_sequence;
  static_assert(is_same_v<typename traits::value_type, T>,
                "the allocator of a list<T> is one for T");

public:
  using typename layers::const_iterator;
  using typename layers::iterator;
  using typename layers::size_type;

  /// An empty list has no memory.
  template <class A = Alloc, detail::if_begin<A> = 0>
  HEADSTART_CONSTEXPR20 list() noexcept(is_nothrow_constructible_v<Alloc>)
      : list(Alloc()) {}
  explicit HEADSTART_CONSTEXPR20 list(const Alloc &alloc) noexcept
      : alloc_(alloc) {}
  /// This many elements, made of nothing. Numbers are 0.
  explicit HEADSTART_CONSTEXPR20 list(size_type count,
                                      const Alloc &alloc = Alloc())
      : list(alloc) {
    for (; count != 0; --count) {
      emplace_back();
    }
  }
  /// This many copies of one value.
  // It isn't a size_type, because a compiler that finds T for two pointers and
  // an allocator would ask a list of pointers for it, which can't be.
  HEADSTART_CONSTEXPR20 list(size_t count, const T &value,
                             const Alloc &alloc = Alloc())
      : list(alloc) {
    for (; count != 0; --count) {
      emplace_back(value);
    }
  }
  /// Copies of the elements from the first to the last.
  template <class From, detail::if_reads<From> = 0>
  HEADSTART_CONSTEXPR20 list(From first, From last,
                             const Alloc &alloc = Alloc())
      : list(alloc) {
    add_from(first, last);
  }
  HEADSTART_CONSTEXPR20 list(std::initializer_list<T> values,
                             const Alloc &alloc = Alloc())
      : list(values.begin(), values.end(), alloc) {}
  /// Copies of the elements of a range.
  template <class Range, detail::if_range_of<Range, T> = 0>
  HEADSTART_CONSTEXPR20 list(from_range_t /*tag*/, Range &&range,
                             const Alloc &alloc = Alloc())
      : list(alloc) {
    add_from(headstart::begin(range), headstart::end(range));
  }

  HEADSTART_CONSTEXPR20 list(const list &other)
      : list(other.begin(), other.end(),
             traits::select_on_container_copy_construction(
                 other.get_allocator())) {}
  HEADSTART_CONSTEXPR20 list(const list &other,
                             const type_identity_t<Alloc> &alloc)
      : list(other.begin(), other.end(), alloc) {}
  /// The other list is empty afterwards.
  HEADSTART_CONSTEXPR20 list(list &&other) noexcept
      : alloc_(static_cast<node_alloc &&>(other.alloc_)) {
    swap_elements(other);
  }
  HEADSTART_CONSTEXPR20 list(list &&other, const type_identity_t<Alloc> &alloc)
      : list(alloc) {
    if (this->shares_memory_with(other)) {
      swap_elements(other);
    } else {
      this->move_elements(other);
    }
  }
  HEADSTART_CONSTEXPR20 ~list() { clear(); }

  // NOLINTNEXTLINE(bugprone-unhandled-self-assignment): assign_copy() sees it.
  HEADSTART_CONSTEXPR20 list &operator=(const list &other) {
    return this->assign_copy(other);
  }
  HEADSTART_CONSTEXPR20 list &operator=(list &&other) noexcept(
      traits::propagate_on_container_move_assignment::value ||
      traits::is_always_equal::value) {
    return this->assign_moved(other);
  }
  HEADSTART_CONSTEXPR20 list &operator=(std::initializer_list<T> values) {
    assign_from(values.begin(), values.end());
    return *this;
  }
  using layers::assign;
  /// Takes this many copies of a value in place of the old elements.
  HEADSTART_CONSTEXPR20 void assign(size_type count, const T &value) {
    iterator at = begin();
    for (; count != 0 && at != end(); --count) {
      *at = value;
      ++at;
    }
    erase(at, end());
    insert(end(), count, value);
  }

  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator begin() noexcept {
    return iterator(end_place()->after);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator begin() const noexcept {
    return const_iterator(end_place()->after);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator end() noexcept {
    return iterator(end_place());
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator end() const noexcept {
    return const_iterator(end_place());
  }

  /// How many elements there are.
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_type size() const noexcept {
    return size_;
  }
  /// Cuts elements off at the end, or adds some that are made of nothing.
  HEADSTART_CONSTEXPR20 void resize(size_type count) {
    while (size_ > count) {
      pop_back();
    }
    list more(count - size_, this->get_allocator());
    splice(end(), more);
  }
  /// Cuts elements off at the end, or adds copies of a value.
  HEADSTART_CONSTEXPR20 void resize(size_type count, const T &value) {
    if (count > size_) {
      insert(end(), count - size_, value);
    }
    while (size_ > count) {
      pop_back();
    }
  }

  /// Makes an element of these arguments behind the last one, or in front of
  /// the first one.
  template <class... Args>
  HEADSTART_CONSTEXPR20 T &emplace_back(Args &&...args) {
    return *emplace(end(), static_cast<Args &&>(args)...);
  }
  template <class... Args>
  HEADSTART_CONSTEXPR20 T &emplace_front(Args &&...args) {
    return *emplace(begin(), static_cast<Args &&>(args)...);
  }
  /// Takes the last element away, or the first one.
  HEADSTART_CONSTEXPR20 void pop_back() noexcept {
    erase(const_iterator(end_place()->before));
  }
  HEADSTART_CONSTEXPR20 void pop_front() noexcept { erase(begin()); }

  /// Makes an element of these arguments in front of the one at `where`.
  template <class... Args>
  HEADSTART_CONSTEXPR20 iterator emplace(const_iterator where, Args &&...args) {
    links *const made =
        detail::make_node(alloc_, static_cast<Args &&>(args)...);
    detail::link_node(where.place(), made);
    ++size_;
    return iterator(made);
  }
  using layers::insert;
  /// Adds this many copies of a value in front of the element at `where`.
  HEADSTART_CONSTEXPR20 iterator insert(const_iterator where, size_type count,
                                        const T &value) {
    list made(count, value, this->get_allocator());
    return put(where, made);
  }

  /// Takes one element away, and gives the place of the next one.
  HEADSTART_CONSTEXPR20 iterator erase(const_iterator where) {
    HEADSTART_EXPECT(where != end(), "a list has no element to erase here");
    links *const gone = where.place();
    links *const next = gone->after;
    detail::unlink_node(gone);
    --size_;
    detail::free_node(alloc_, static_cast<node *>(gone));
    return iterator(next);
  }
  /// Takes these elements away, and gives the place of the one behind them.
  HEADSTART_CONSTEXPR20 iterator erase(const_iterator first,
                                       const_iterator last) {
    detail::join(first.place()->before, last.place());
    size_ -= end_nodes(first.place(), last.place());
    return iterator(last.place());
  }
  /// Takes all elements away.
  HEADSTART_CONSTEXPR20 void clear() noexcept { erase(begin(), end()); }

  /// Moves all elements of another list to the place in front of `where`.
  HEADSTART_CONSTEXPR20 void splice(const_iterator where, list &other) {
    HEADSTART_EXPECT(__builtin_addressof(other) != this,
                     "splice() of a list into itself");
    splice_nodes(where, other, other.begin(), other.end(), other.size_);
  }
  HEADSTART_CONSTEXPR20 void splice(const_iterator where, list &&other) {
    splice(where, other);
  }
  /// Moves one element of another list, or of this one.
  HEADSTART_CONSTEXPR20 void splice(const_iterator where, list &other,
                                    const_iterator one) {
    if (where != one) {
      const_iterator next = one;
      splice_nodes(where, other, one, ++next, 1);
    }
  }
  HEADSTART_CONSTEXPR20 void splice(const_iterator where, list &&other,
                                    const_iterator one) {
    splice(where, other, one);
  }
  /// Moves the elements from the first to the last one. `where` isn't between
  /// them.
  HEADSTART_CONSTEXPR20 void splice(const_iterator where, list &other,
                                    const_iterator first, const_iterator last) {
    size_type count = 0;
    if (__builtin_addressof(other) != this) {
      for (const_iterator at = first; at != last; ++at) {
        ++count;
      }
    }
    splice_nodes(where, other, first, last, count);
  }
  HEADSTART_CONSTEXPR20 void splice(const_iterator where, list &&other,
                                    const_iterator first, const_iterator last) {
    splice(where, other, first, last);
  }

  /// Takes away all elements that are equal to a value or pass a test, and says
  /// how many there were.
  HEADSTART_CONSTEXPR20 size_type remove(const T &value) {
    return remove_if([&](const T &element) { return element == value; });
  }
  template <class Predicate>
  HEADSTART_CONSTEXPR20 size_type remove_if(Predicate passes) {
    // They end last, because the value may be one of them.
    list gone(this->get_allocator());
    for (iterator at = begin(); at != end();) {
      const iterator one = at++;
      if (detail::truth(passes(*one))) {
        gone.splice(gone.end(), *this, one);
      }
    }
    return gone.size_;
  }
  /// Takes away all elements that are equal to the one before them.
  HEADSTART_CONSTEXPR20 size_type unique() {
    return unique(detail::by_equality());
  }
  template <class Same> HEADSTART_CONSTEXPR20 size_type unique(Same same) {
    list gone(this->get_allocator());
    iterator kept = begin();
    for (iterator at = kept; at != end();) {
      const iterator one = at++;
      if (one != kept && detail::truth(same(*kept, *one))) {
        gone.splice(gone.end(), *this, one);
      } else {
        kept = one;
      }
    }
    return gone.size_;
  }

  /// Moves all elements of another list to their places in this one. Both are
  /// sorted. Of equal elements, those of this list come first.
  HEADSTART_CONSTEXPR20 void merge(list &other) {
    merge(other, detail::by_less());
  }
  HEADSTART_CONSTEXPR20 void merge(list &&other) { merge(other); }
  template <class Less>
  HEADSTART_CONSTEXPR20 void merge(list &other, Less less) {
    if (__builtin_addressof(other) == this) {
      return;
    }
    for (iterator at = begin(); at != end() && !other.empty();) {
      if (detail::truth(less(*other.begin(), *at))) {
        splice(at, other, other.begin());
      } else {
        ++at;
      }
    }
    splice(end(), other);
  }
  template <class Less>
  HEADSTART_CONSTEXPR20 void merge(list &&other, Less less) {
    merge(other, less);
  }

  /// Sorts the elements. Equal ones stay in their order. If a comparison
  /// throws, all are where they were.
  HEADSTART_CONSTEXPR20 void sort() { sort(detail::by_less()); }
  template <class Less> HEADSTART_CONSTEXPR20 void sort(Less less) {
    if (size_ < 2) {
      return;
    }
    links *const end = end_place();
    detail::ring_repair ring(*end);
    links *rest = end->after;
    end->after = detail::take_sorted(rest, size_, end, [&](links *a, links *b) {
      return detail::truth(less(*iterator(a), *iterator(b)));
    });
    ring.forward_is_right = true;
  }
  /// Turns the order of the elements round.
  HEADSTART_CONSTEXPR20 void reverse() noexcept {
    detail::reverse_ring(*end_place());
  }

private:
  /// The end as a place, also for a function that only reads. Nobody gets a way
  /// to change it: an iterator that reads has no other.
  [[nodiscard]] HEADSTART_CONSTEXPR20 links *end_place() const noexcept {
    auto *const end = const_cast<links *>(&end_);
    // In a constant, GCC gives an object another address when a function
    // returns it, and before GCC 13 also when it is a parameter. No pointer in
    // other memory follows, so the nodes hear of it here. Visual Studio can't
    // even read through such a pointer, if a function has made this by new.
    if (headstart::is_constant_evaluated()) {
      if (HEADSTART_MSVC && size_ == 0) {
        detail::close_ring(*end);
      } else if (end->before->after != end) {
        detail::settle_ring(*end, end->before->after);
      }
    }
    return end;
  }
  /// Ends the nodes from one to another, which are in no ring any more, and
  /// says how many.
  HEADSTART_CONSTEXPR20 size_type end_nodes(links *first,
                                            const links *last) noexcept {
    size_type count = 0;
    while (first != last) {
      links *const next = first->after;
      detail::free_node(alloc_, static_cast<node *>(first));
      first = next;
      ++count;
    }
    return count;
  }
  HEADSTART_CONSTEXPR20 void splice_nodes(const_iterator where, list &other,
                                          const_iterator first,
                                          const_iterator last,
                                          size_type count) {
    HEADSTART_EXPECT(this->shares_memory_with(other),
                     "splice() between lists with different allocators");
    detail::move_nodes(where.place(), first.place(), last.place());
    other.size_ -= count;
    size_ += count;
  }
  /// Moves all elements of a new list to the place in front of `where`, and
  /// gives the place of the first one.
  HEADSTART_CONSTEXPR20 iterator put(const_iterator where, list &made) {
    const links *const before = where.place()->before;
    splice(where, made);
    return iterator(before->after);
  }
  template <class From, class End>
  HEADSTART_CONSTEXPR20 void add_from(From first, End last) {
    for (; first != last; ++first) {
      emplace_back(*first);
    }
  }

  // For the layers below.
  HEADSTART_CONSTEXPR20 void give_back() noexcept { clear(); }
  HEADSTART_CONSTEXPR20 void swap_elements(list &other) noexcept {
    detail::swap_rings(*end_place(), *other.end_place());
    detail::swap_values(size_, other.size_);
  }
  template <class From, class End>
  HEADSTART_CONSTEXPR20 void append_from(From first, End last) {
    insert_from(end(), first, last);
  }
  template <class From, class End>
  HEADSTART_CONSTEXPR20 iterator insert_from(const_iterator where, From first,
                                             End last) {
    list made(this->get_allocator());
    made.add_from(first, last);
    return put(where, made);
  }
  template <class From, class End>
  HEADSTART_CONSTEXPR20 void assign_from(From first, End last) {
    iterator at = begin();
    for (; first != last && at != end(); ++first) {
      *at = *first;
      ++at;
    }
    erase(at, end());
    append_from(first, last);
  }

  links end_{&end_, &end_};
  size_type size_ = 0;
  HEADSTART_NO_UNIQUE_ADDRESS node_alloc alloc_;
};

template <class It, class Alloc = allocator<detail::iter_value<It>>,
          detail::if_reads<It> = 0, detail::if_allocator<Alloc> = 0>
list(It, It, Alloc = Alloc()) -> list<detail::iter_value<It>, Alloc>;
template <class Range, class Alloc = allocator<detail::range_value<Range>>,
          detail::if_allocator<Alloc> = 0>
list(from_range_t, Range &&, Alloc = Alloc())
    -> list<detail::range_value<Range>, Alloc>;

template <class T, class Alloc>
HEADSTART_CONSTEXPR20 void
swap(list<T, Alloc> &a, list<T, Alloc> &b) noexcept(noexcept(a.swap(b))) {
  a.swap(b);
}

/// Takes away all elements that are equal to a value or pass a test, and says
/// how many there were. No other element moves.
template <class T, class Alloc, class U = T>
HEADSTART_CONSTEXPR20 typename list<T, Alloc>::size_type
erase(list<T, Alloc> &from, const U &value) {
  return from.remove_if([&](auto &element) { return element == value; });
}
template <class T, class Alloc, class Predicate>
HEADSTART_CONSTEXPR20 typename list<T, Alloc>::size_type
erase_if(list<T, Alloc> &from, Predicate passes) {
  return from.remove_if(passes);
}

namespace pmr {
/// The same with memory from a memory_resource, see memory_resource.hpp.
template <class T> using list = headstart::list<T, polymorphic_allocator<T>>;
} // namespace pmr

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

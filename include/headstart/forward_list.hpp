#ifndef HEADSTART_FORWARD_LIST_HPP
#define HEADSTART_FORWARD_LIST_HPP

#include "detail/allocator.hpp"
#include "detail/container_layers.hpp"
#include "detail/from_range.hpp"
#include "detail/node.hpp"
#include "detail/pmr.hpp"
#include "detail/sort_links.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The header <forward_list>: elements in nodes that know only the next one.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {
/// What a node knows of the others: the next one, or nullptr behind the last.
struct next_link {
  next_link *after;

  // The name that an iterator knows, see node.hpp.
  [[nodiscard]] constexpr next_link *step_forward() const noexcept {
    return after;
  }
};

/// What is special about a forward_list: its nodes, and how they come and go.
/// container_layers.hpp adds what all containers have.
template <class T, class Alloc> class forward_list_elements {
  using node = detail::node<next_link, T>;
  using traits = allocator_traits<Alloc>;
  using node_alloc = typename traits::template rebind_alloc<node>;
  static_assert(is_same_v<typename traits::value_type, T>,
                "the allocator of a forward_list<T> is one for T");

protected:
  using links = next_link;

public:
  using value_type = T;
  using reference = T &;
  using const_reference = const T &;
  using iterator = node_iterator<links, T>;
  using const_iterator = node_iterator<links, const T>;
  using allocator_type = Alloc;
  using size_type = typename traits::size_type;
  using difference_type = typename traits::difference_type;
  using pointer = typename traits::pointer;
  using const_pointer = typename traits::const_pointer;

  template <class A = Alloc, if_begin<A> = 0>
  HEADSTART_CONSTEXPR20
  forward_list_elements() noexcept(is_nothrow_constructible_v<Alloc>)
      : forward_list_elements(Alloc()) {}
  HEADSTART_CONSTEXPR20 forward_list_elements(const Alloc &alloc) noexcept
      : alloc_(alloc) {}
  /// The other one is empty afterwards.
  HEADSTART_CONSTEXPR20
  forward_list_elements(forward_list_elements &&other) noexcept
      : alloc_(static_cast<node_alloc &&>(other.alloc_)) {
    swap_elements(other);
  }
  forward_list_elements(const forward_list_elements &) = delete;
  forward_list_elements &operator=(const forward_list_elements &) = delete;

  /// Takes these elements in place of the old ones.
  template <class From, if_reads<From> = 0>
  HEADSTART_CONSTEXPR20 void assign(From first, From last) {
    assign_from(first, last);
  }
  HEADSTART_CONSTEXPR20 void assign(std::initializer_list<T> values) {
    assign_from(values.begin(), values.end());
  }
  template <class Range, if_range_of<Range, T> = 0>
  HEADSTART_CONSTEXPR20 void assign_range(Range &&range) {
    assign_from(headstart::begin(range), headstart::end(range));
  }
  /// Takes this many copies of a value in place of the old elements.
  HEADSTART_CONSTEXPR20 void assign(size_type count, const T &value) {
    links *at = start();
    for (; count != 0 && at->after != nullptr; --count) {
      at = at->after;
      *iterator(at) = value;
    }
    erase_after(const_iterator(at), end());
    insert_same(const_iterator(at), count, value);
  }

  /// The place in front of the first element, where no element is.
  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator before_begin() noexcept {
    return iterator(start());
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator
  before_begin() const noexcept {
    return const_iterator(start());
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator
  cbefore_begin() const noexcept {
    return before_begin();
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator begin() noexcept {
    return iterator(start_.after);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator begin() const noexcept {
    return const_iterator(start_.after);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator end() noexcept {
    return iterator(nullptr);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator end() const noexcept {
    return const_iterator(nullptr);
  }

  /// The first element, which has to be there.
  [[nodiscard]] HEADSTART_CONSTEXPR20 T &front() noexcept {
    HEADSTART_EXPECT(begin() != end(), "front() of an empty forward_list");
    return *begin();
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const T &front() const noexcept {
    HEADSTART_EXPECT(begin() != end(), "front() of an empty forward_list");
    return *begin();
  }

  /// Makes an element of these arguments in front of the first one.
  template <class... Args>
  HEADSTART_CONSTEXPR20 T &emplace_front(Args &&...args) {
    return add(start(), static_cast<Args &&>(args)...)->value;
  }
  HEADSTART_CONSTEXPR20 void push_front(const T &value) {
    emplace_front(value);
  }
  HEADSTART_CONSTEXPR20 void push_front(T &&value) {
    emplace_front(static_cast<T &&>(value));
  }
  /// Adds the elements of a range in front of the first one, in their order.
  template <class Range, if_range_of<Range, T> = 0>
  HEADSTART_CONSTEXPR20 void prepend_range(Range &&range) {
    insert_range_after(before_begin(), range);
  }
  /// Takes the first element away.
  HEADSTART_CONSTEXPR20 void pop_front() { erase_after(before_begin()); }

  /// Makes an element of these arguments behind the one at `where`.
  template <class... Args>
  HEADSTART_CONSTEXPR20 iterator emplace_after(const_iterator where,
                                               Args &&...args) {
    return iterator(add(where.place(), static_cast<Args &&>(args)...));
  }
  /// Adds elements behind the one at `where`, and gives the place of the last
  /// new one, or `where` if there is none.
  HEADSTART_CONSTEXPR20 iterator insert_after(const_iterator where,
                                              const T &value) {
    return emplace_after(where, value);
  }
  HEADSTART_CONSTEXPR20 iterator insert_after(const_iterator where, T &&value) {
    return emplace_after(where, static_cast<T &&>(value));
  }
  HEADSTART_CONSTEXPR20 iterator insert_after(const_iterator where,
                                              size_type count, const T &value) {
    return insert_same(where, count, value);
  }
  template <class From, if_reads<From> = 0>
  HEADSTART_CONSTEXPR20 iterator insert_after(const_iterator where, From first,
                                              From last) {
    return insert_from(where, first, last);
  }
  HEADSTART_CONSTEXPR20 iterator insert_after(const_iterator where,
                                              std::initializer_list<T> values) {
    return insert_from(where, values.begin(), values.end());
  }
  template <class Range, if_range_of<Range, T> = 0>
  HEADSTART_CONSTEXPR20 iterator insert_range_after(const_iterator where,
                                                    Range &&range) {
    return insert_from(where, headstart::begin(range), headstart::end(range));
  }

  /// Takes the element behind the one at `where` away, and gives the place of
  /// the next one.
  HEADSTART_CONSTEXPR20 iterator erase_after(const_iterator where) {
    HEADSTART_EXPECT(where.place()->after != nullptr,
                     "a forward_list has no element to erase here");
    return erase_after(where, const_iterator(where.place()->after->after));
  }
  /// Takes the elements between two places away, and gives the second one.
  HEADSTART_CONSTEXPR20 iterator erase_after(const_iterator before,
                                             const_iterator last) {
    if (before != last) {
      links *gone = before.place()->after;
      before.place()->after = last.place();
      while (gone != last.place()) {
        links *const next = gone->after;
        detail::free_node(alloc_, static_cast<node *>(gone));
        gone = next;
      }
    }
    return iterator(last.place());
  }
  /// Takes all elements away.
  HEADSTART_CONSTEXPR20 void clear() noexcept {
    erase_after(before_begin(), end());
  }
  /// Cuts elements off at the end, or adds some that are made of nothing.
  HEADSTART_CONSTEXPR20 void resize(size_type count) { resize_with(count); }
  /// Cuts elements off at the end, or adds copies of a value.
  HEADSTART_CONSTEXPR20 void resize(size_type count, const T &value) {
    resize_with(count, value);
  }

  /// Takes away all elements that are equal to a value or pass a test, and says
  /// how many there were.
  HEADSTART_CONSTEXPR20 size_type remove(const T &value) {
    return remove_if([&](const T &element) { return element == value; });
  }
  template <class Predicate>
  HEADSTART_CONSTEXPR20 size_type remove_if(Predicate passes) {
    return remove_behind(start(), [&](links *at) {
      return detail::truth(passes(*iterator(at->after)));
    });
  }
  /// Takes away all elements that are equal to the one before them.
  HEADSTART_CONSTEXPR20 size_type unique() {
    return unique(detail::by_equality());
  }
  template <class Same> HEADSTART_CONSTEXPR20 size_type unique(Same same) {
    if (begin() == end()) {
      return 0;
    }
    return remove_behind(start_.after, [&](links *at) {
      return detail::truth(same(*iterator(at), *iterator(at->after)));
    });
  }

  /// Sorts the elements. Equal ones stay in their order. If a comparison
  /// throws, all are still there.
  HEADSTART_CONSTEXPR20 void sort() { sort(detail::by_less()); }
  template <class Less> HEADSTART_CONSTEXPR20 void sort(Less less) {
    size_type count = 0;
    for (const links *at = start_.after; at != nullptr; at = at->after) {
      ++count;
    }
    if (count > 1) {
      detail::sort_behind(start(), count, [&](links *a, links *b) {
        return detail::truth(less(*iterator(a), *iterator(b)));
      });
    }
  }
  /// Turns the order of the elements round.
  HEADSTART_CONSTEXPR20 void reverse() noexcept {
    links *turned = nullptr;
    while (start_.after != nullptr) {
      links *const next = start_.after->after;
      start_.after->after = turned;
      turned = start_.after;
      start_.after = next;
    }
    start_.after = turned;
  }

protected:
  /// The place in front of the first element, also for a function that only
  /// reads. Nobody gets a way to change it: an iterator that reads has no
  /// other.
  [[nodiscard]] HEADSTART_CONSTEXPR20 links *start() const noexcept {
    return const_cast<links *>(&start_);
  }
  /// Moves the node behind one to the place behind another one.
  static HEADSTART_CONSTEXPR20 void move_one(links *to, links *from) noexcept {
    links *const moved = from->after;
    if (to != moved) {
      from->after = moved->after;
      moved->after = to->after;
      to->after = moved;
    }
  }
  /// Makes an element behind another one, and gives its node.
  template <class... Args>
  HEADSTART_CONSTEXPR20 node *add(links *before, Args &&...args) {
    node *const made = detail::make_node(alloc_, static_cast<Args &&>(args)...);
    made->after = before->after;
    before->after = made;
    return made;
  }
  /// Moves all elements of a new list, up to the node `last`, to the place
  /// behind `where`.
  HEADSTART_CONSTEXPR20 iterator put(const_iterator where,
                                     forward_list_elements &made, links *last) {
    if (made.start_.after == nullptr) {
      return iterator(where.place());
    }
    last->after = where.place()->after;
    where.place()->after = made.start_.after;
    made.start_.after = nullptr;
    return iterator(last);
  }
  /// Adds this many elements that are made of nothing or of one value.
  template <class... Value>
  HEADSTART_CONSTEXPR20 iterator insert_same(const_iterator where,
                                             size_type count,
                                             const Value &...value) {
    owning<forward_list_elements> made{Alloc(alloc_)};
    links *last = made.start();
    for (; count != 0; --count) {
      last = made.add(last, value...);
    }
    return put(where, made, last);
  }
  template <class From, class End>
  HEADSTART_CONSTEXPR20 iterator insert_from(const_iterator where, From first,
                                             End end) {
    owning<forward_list_elements> made{Alloc(alloc_)};
    links *last = made.start();
    for (; first != end; ++first) {
      last = made.add(last, *first);
    }
    return put(where, made, last);
  }
  template <class From, class End>
  HEADSTART_CONSTEXPR20 void assign_from(From first, End last) {
    links *at = start();
    for (; first != last && at->after != nullptr; ++first) {
      at = at->after;
      *iterator(at) = *first;
    }
    erase_after(const_iterator(at), end());
    insert_from(const_iterator(at), first, last);
  }
  template <class... Value>
  HEADSTART_CONSTEXPR20 void resize_with(size_type count,
                                         const Value &...value) {
    links *at = start();
    for (; count != 0 && at->after != nullptr; --count) {
      at = at->after;
    }
    erase_after(const_iterator(at), end());
    insert_same(const_iterator(at), count, value...);
  }
  /// Takes away each element behind another one if a test of the node in front
  /// of it says so.
  template <class Test>
  HEADSTART_CONSTEXPR20 size_type remove_behind(links *at, const Test &goes) {
    // They end last, because the value may be one of them.
    owning<forward_list_elements> gone{Alloc(alloc_)};
    links *last = gone.start();
    size_type count = 0;
    while (at->after != nullptr) {
      if (goes(at)) {
        move_one(last, at);
        last = last->after;
        ++count;
      } else {
        at = at->after;
      }
    }
    return count;
  }

  // For the layers above.
  HEADSTART_CONSTEXPR20 void give_back() noexcept { clear(); }
  HEADSTART_CONSTEXPR20 void
  swap_elements(forward_list_elements &other) noexcept {
    detail::swap_values(start_.after, other.start_.after);
  }
  HEADSTART_CONSTEXPR20 void copy_elements(const forward_list_elements &other) {
    assign_from(other.begin(), other.end());
  }
  HEADSTART_CONSTEXPR20 void move_elements(forward_list_elements &other) {
    clear();
    links *last = start();
    for (T &value : other) {
      last = add(last, static_cast<T &&>(value));
    }
  }

  links start_{nullptr};
  HEADSTART_NO_UNIQUE_ADDRESS node_alloc alloc_;
};

} // namespace detail

/// Elements in nodes that know only the next one.
///
///     hs::forward_list<int> primes{2, 5};
///     primes.insert_after(primes.begin(), 3);
///     primes.push_front(1);
///
/// It is as large as a pointer. All its functions change what is behind a
/// place, and before_begin() is the place in front of the first element. An
/// element never moves, also not when it goes to another list. If an element
/// can't be made, the list is as before.
template <class T, class Alloc = allocator<T>>
class forward_list : public detail::container_functions<
                         detail::forward_list_elements<T, Alloc>, true> {
  using elements = detail::forward_list_elements<T, Alloc>;
  using base = detail::container_functions<elements, true>;
  using traits = allocator_traits<Alloc>;
  using typename base::links;

public:
  using typename base::const_iterator;
  using typename base::iterator;
  using typename base::size_type;

  /// An empty list has no memory.
  template <class A = Alloc, detail::if_begin<A> = 0>
  HEADSTART_CONSTEXPR20
  forward_list() noexcept(is_nothrow_constructible_v<Alloc>)
      : base{} {}
  explicit HEADSTART_CONSTEXPR20 forward_list(const Alloc &alloc) noexcept
      : base{alloc} {}
  /// This many elements, made of nothing. Numbers are 0.
  explicit HEADSTART_CONSTEXPR20 forward_list(size_type count,
                                              const Alloc &alloc = Alloc())
      : forward_list(alloc) {
    this->insert_same(this->before_begin(), count);
  }
  /// This many copies of one value.
  // It isn't a size_type, because a compiler that finds T for two pointers and
  // an allocator would ask a list of pointers for it, which can't be.
  HEADSTART_CONSTEXPR20 forward_list(size_t count, const T &value,
                                     const Alloc &alloc = Alloc())
      : forward_list(alloc) {
    this->insert_same(this->before_begin(), count, value);
  }
  /// Copies of the elements from the first to the last.
  template <class From, detail::if_reads<From> = 0>
  HEADSTART_CONSTEXPR20 forward_list(From first, From last,
                                     const Alloc &alloc = Alloc())
      : forward_list(alloc) {
    this->insert_from(this->before_begin(), first, last);
  }
  HEADSTART_CONSTEXPR20 forward_list(std::initializer_list<T> values,
                                     const Alloc &alloc = Alloc())
      : forward_list(values.begin(), values.end(), alloc) {}
  /// Copies of the elements of a range.
  template <class Range, detail::if_range_of<Range, T> = 0>
  HEADSTART_CONSTEXPR20 forward_list(from_range_t /*tag*/, Range &&range,
                                     const Alloc &alloc = Alloc())
      : forward_list(alloc) {
    this->prepend_range(range);
  }

  HEADSTART_CONSTEXPR20 forward_list(const forward_list &other)
      : forward_list(other.begin(), other.end(),
                     traits::select_on_container_copy_construction(
                         other.get_allocator())) {}
  HEADSTART_CONSTEXPR20 forward_list(const forward_list &other,
                                     const type_identity_t<Alloc> &alloc)
      : forward_list(other.begin(), other.end(), alloc) {}
  /// The other list is empty afterwards.
  HEADSTART_CONSTEXPR20 forward_list(forward_list &&other) noexcept
      : base{static_cast<elements &&>(other)} {}
  HEADSTART_CONSTEXPR20 forward_list(forward_list &&other,
                                     const type_identity_t<Alloc> &alloc)
      : forward_list(alloc) {
    if (detail::share_memory(this->alloc_, other.alloc_)) {
      this->swap_elements(other);
    } else {
      this->move_elements(other);
    }
  }
  HEADSTART_CONSTEXPR20 ~forward_list() { this->clear(); }

  // NOLINTNEXTLINE(bugprone-unhandled-self-assignment): assign_copy() sees it.
  HEADSTART_CONSTEXPR20 forward_list &operator=(const forward_list &other) {
    this->assign_copy(other);
    return *this;
  }
  HEADSTART_CONSTEXPR20 forward_list &operator=(forward_list &&other) noexcept(
      traits::propagate_on_container_move_assignment::value ||
      traits::is_always_equal::value) {
    this->assign_moved(other);
    return *this;
  }
  HEADSTART_CONSTEXPR20 forward_list &
  operator=(std::initializer_list<T> values) {
    this->assign(values);
    return *this;
  }

  /// Moves all elements of another list to the place behind `where`.
  HEADSTART_CONSTEXPR20 void splice_after(const_iterator where,
                                          forward_list &other) {
    HEADSTART_EXPECT(__builtin_addressof(other) != this,
                     "splice_after() of a list into itself");
    splice_after(where, other, other.before_begin(), other.end());
  }
  HEADSTART_CONSTEXPR20 void splice_after(const_iterator where,
                                          forward_list &&other) {
    splice_after(where, other);
  }
  /// Moves the element behind `one`, of another list or of this one.
  HEADSTART_CONSTEXPR20 void splice_after(const_iterator where,
                                          [[maybe_unused]] forward_list &other,
                                          const_iterator one) {
    HEADSTART_EXPECT(detail::share_memory(this->alloc_, other.alloc_),
                     "splice_after() between lists with different allocators");
    this->move_one(where.place(), one.place());
  }
  HEADSTART_CONSTEXPR20 void
  splice_after(const_iterator where, forward_list &&other, const_iterator one) {
    splice_after(where, other, one);
  }
  /// Moves the elements between two places. `where` isn't one of them.
  HEADSTART_CONSTEXPR20 void splice_after(const_iterator where,
                                          [[maybe_unused]] forward_list &other,
                                          const_iterator before,
                                          const_iterator last) {
    HEADSTART_EXPECT(detail::share_memory(this->alloc_, other.alloc_),
                     "splice_after() between lists with different allocators");
    links *const first = before.place()->after;
    if (before == last || first == last.place()) {
      return;
    }
    // Who searches for the last one of them needs time. It isn't necessary if
    // the same comes behind it as before, as at the end of both lists.
    links *back = where.place()->after == last.place() ? nullptr : first;
    while (back != nullptr && back->after != last.place()) {
      back = back->after;
    }
    before.place()->after = last.place();
    if (back != nullptr) {
      back->after = where.place()->after;
    }
    where.place()->after = first;
  }
  HEADSTART_CONSTEXPR20 void splice_after(const_iterator where,
                                          forward_list &&other,
                                          const_iterator before,
                                          const_iterator last) {
    splice_after(where, other, before, last);
  }

  /// Moves all elements of another list to their places in this one. Both are
  /// sorted. Of equal elements, those of this list come first.
  HEADSTART_CONSTEXPR20 void merge(forward_list &other) {
    merge(other, detail::by_less());
  }
  HEADSTART_CONSTEXPR20 void merge(forward_list &&other) { merge(other); }
  template <class Less>
  HEADSTART_CONSTEXPR20 void merge(forward_list &other, Less less) {
    if (__builtin_addressof(other) == this) {
      return;
    }
    links *at = this->start();
    while (at->after != nullptr && !other.empty()) {
      if (detail::truth(less(*other.begin(), *iterator(at->after)))) {
        splice_after(const_iterator(at), other, other.before_begin());
      }
      at = at->after;
    }
    splice_after(const_iterator(at), other);
  }
  template <class Less>
  HEADSTART_CONSTEXPR20 void merge(forward_list &&other, Less less) {
    merge(other, less);
  }
};

template <class It, class Alloc = allocator<detail::iter_value<It>>,
          detail::if_reads<It> = 0, detail::if_allocator<Alloc> = 0>
forward_list(It, It, Alloc = Alloc())
    -> forward_list<detail::iter_value<It>, Alloc>;
template <class Range, class Alloc = allocator<detail::range_value<Range>>,
          detail::if_allocator<Alloc> = 0>
forward_list(from_range_t, Range &&, Alloc = Alloc())
    -> forward_list<detail::range_value<Range>, Alloc>;

template <class T, class Alloc>
HEADSTART_CONSTEXPR20 void
swap(forward_list<T, Alloc> &a,
     forward_list<T, Alloc> &b) noexcept(noexcept(a.swap(b))) {
  a.swap(b);
}

/// Takes away all elements that are equal to a value or pass a test, and says
/// how many there were. No other element moves.
template <class T, class Alloc, class U = T>
HEADSTART_CONSTEXPR20 typename forward_list<T, Alloc>::size_type
erase(forward_list<T, Alloc> &from, const U &value) {
  return from.remove_if([&](auto &element) { return element == value; });
}
template <class T, class Alloc, class Predicate>
HEADSTART_CONSTEXPR20 typename forward_list<T, Alloc>::size_type
erase_if(forward_list<T, Alloc> &from, Predicate passes) {
  return from.remove_if(passes);
}

namespace pmr {
/// The same with memory from a memory_resource, see memory_resource.hpp.
template <class T>
using forward_list = headstart::forward_list<T, polymorphic_allocator<T>>;
} // namespace pmr

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

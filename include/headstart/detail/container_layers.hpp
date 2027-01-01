#ifndef HEADSTART_DETAIL_CONTAINER_LAYERS_HPP
#define HEADSTART_DETAIL_CONTAINER_LAYERS_HPP

#include "allocator_traits.hpp"
#include "container_arguments.hpp"
#include "equal.hpp"
#include "initializer_list.hpp"
#include "predicates.hpp"
#include "range_access.hpp"
#include "relations.hpp"
#include "remove.hpp"
#include "reverse_iterator.hpp"
#include "swap.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What containers have in common. The lowest class of a container, `Base`,
/// has its elements and what is special about it. These layers stand on that,
/// each one on the one before:
///
///     container_functions    empty(), cbegin(), rbegin(), swap(), max_size()
///                            and others, and ==, < and <=> if Ordered is true
///     sequence_functions     push_back(), insert(), assign() and others, in
///                            all the forms that stand for one or two of them
///
/// There are so few because a constant walks through all of them whenever it
/// looks at a member of the lowest class.
///
/// On top is the container. The layers have no constructor, destructor and `=`,
/// because in a constant each of them is one more call. So if a constructor of
/// the container throws, its destructor is the only one that runs, and only if
/// there is something to give back.
///
/// `Base` has the names of its types, begin(), end(), size() and clear(), and a
/// constructor for an allocator. It has for these layers:
///
///     alloc_                 its allocator
///     give_back()            ends all elements and gives the memory back
///     swap_elements(other)   exchanges everything but the allocators
///     copy_elements(other)   becomes equal to another one
///     move_elements(other)   the same, and moves from each element
///
/// A flat container has its elements in other containers. It needs none of
/// these, and brings a swap() and a max_size() of its own.
///
/// So a layer only calls what is below it. A base that casts itself to the
/// container would be shorter, but Visual Studio refuses that cast in a
/// constant if the container is in an array and not its first element.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Whether one of two allocators can give back what the other one allocated.
template <class Alloc>
[[nodiscard]] constexpr bool
share_memory([[maybe_unused]] const Alloc &a,
             [[maybe_unused]] const Alloc &b) noexcept {
  if constexpr (allocator_traits<Alloc>::is_always_equal::value) {
    return true;
  } else {
    return a == b;
  }
}
/// Whether two containers can always exchange their memory.
template <class Base> constexpr bool swaps_memory() noexcept {
  using traits = allocator_traits<typename Base::allocator_type>;
  return traits::propagate_on_container_swap::value ||
         traits::is_always_equal::value;
}
/// How many elements there could be, if there were memory without end.
template <class Alloc>
[[nodiscard]] constexpr typename allocator_traits<Alloc>::size_type
most_elements(const Alloc &alloc) noexcept {
  using number = typename allocator_traits<Alloc>::size_type;
  const number most = allocator_traits<Alloc>::max_size(alloc);
  const number countable = static_cast<number>(-1) / 2;
  return most < countable ? most : countable;
}

/// The same as one of these lowest classes, and gives its memory back at the
/// end. For functions of that class that need another one for a moment.
template <class Elements> class owning : public Elements {
public:
  template <class... Args>
  HEADSTART_CONSTEXPR20 explicit owning(const Args &...args)
      : Elements(args...) {}
  owning(const owning &) = delete;
  owning &operator=(const owning &) = delete;
  HEADSTART_CONSTEXPR20 ~owning() { this->give_back(); }
};

template <class Base, bool /*Ordered*/>
class container_functions : public Base {
public:
  using typename Base::const_iterator;

  /// Whether there are no elements.
  [[nodiscard]] constexpr bool empty() const noexcept {
    return this->begin() == this->end();
  }
  /// The first element and the place behind the last one, only to read.
  [[nodiscard]] constexpr const_iterator cbegin() const noexcept {
    return this->begin();
  }
  [[nodiscard]] constexpr const_iterator cend() const noexcept {
    return this->end();
  }
  /// The last element and the place before the first one, for a walk from the
  /// back to the front. Only there if Base names a reverse_iterator.
  template <class B = Base>
  [[nodiscard]] constexpr typename B::reverse_iterator rbegin() noexcept {
    return typename B::reverse_iterator(this->end());
  }
  template <class B = Base>
  [[nodiscard]] constexpr typename B::const_reverse_iterator
  rbegin() const noexcept {
    return typename B::const_reverse_iterator(this->end());
  }
  template <class B = Base>
  [[nodiscard]] constexpr typename B::reverse_iterator rend() noexcept {
    return typename B::reverse_iterator(this->begin());
  }
  template <class B = Base>
  [[nodiscard]] constexpr typename B::const_reverse_iterator
  rend() const noexcept {
    return typename B::const_reverse_iterator(this->begin());
  }
  template <class B = Base>
  [[nodiscard]] constexpr typename B::const_reverse_iterator
  crbegin() const noexcept {
    return rbegin();
  }
  template <class B = Base>
  [[nodiscard]] constexpr typename B::const_reverse_iterator
  crend() const noexcept {
    return rend();
  }

  /// How many elements there could be, if there were memory without end.
  [[nodiscard]] constexpr typename Base::size_type max_size() const noexcept {
    return detail::most_elements(this->alloc_);
  }
  template <class B = Base>
  [[nodiscard]] constexpr typename B::allocator_type
  get_allocator() const noexcept {
    return typename B::allocator_type(this->alloc_);
  }
  /// Exchanges the elements of two containers without a move of any of them.
  constexpr void
  swap(container_functions &other) noexcept(detail::swaps_memory<Base>()) {
    using traits = allocator_traits<typename Base::allocator_type>;
    if constexpr (traits::propagate_on_container_swap::value) {
      detail::swap_values(this->alloc_, other.alloc_);
    }
    this->swap_elements(other);
  }

protected:
  /// What `self = other` does, where Self is the container.
  template <class Self> constexpr void assign_copy(const Self &other) {
    using traits = allocator_traits<typename Base::allocator_type>;
    if (this == __builtin_addressof(other)) {
      return;
    }
    if constexpr (traits::propagate_on_container_copy_assignment::value) {
      if (!detail::share_memory(this->alloc_, other.alloc_)) {
        // The new allocator can't give back the old memory, so both stay until
        // the copy is there.
        Self copy(other, other.get_allocator());
        detail::swap_values(this->alloc_, copy.alloc_);
        this->swap_elements(copy);
        return;
      }
      this->alloc_ = other.alloc_;
    }
    this->copy_elements(other);
  }
  /// What `self = move(other)` does.
  constexpr void assign_moved(container_functions &other) {
    using traits = allocator_traits<typename Base::allocator_type>;
    if constexpr (traits::propagate_on_container_move_assignment::value) {
      this->give_back();
      this->alloc_ = static_cast<decltype(this->alloc_) &&>(other.alloc_);
      this->swap_elements(other);
    } else if (detail::share_memory(this->alloc_, other.alloc_)) {
      this->give_back();
      this->swap_elements(other);
    } else {
      this->move_elements(other);
    }
  }
};

template <class Base>
[[nodiscard]] constexpr bool
operator==(const container_functions<Base, true> &a,
           const container_functions<Base, true> &b) {
  if constexpr (knows_size<Base>) {
    return a.size() == b.size() &&
           headstart::equal(a.begin(), a.end(), b.begin());
  } else {
    return headstart::equal(a.begin(), a.end(), b.begin(), b.end());
  }
}
template <class Base>
[[nodiscard]] constexpr bool
operator<(const container_functions<Base, true> &a,
          const container_functions<Base, true> &b) {
  return headstart::lexicographical_compare(a.begin(), a.end(), b.begin(),
                                            b.end());
}
HEADSTART_RELATIONS_OF((template <class Base>),
                       (container_functions<Base, true>));
#if HEADSTART_CONCEPTS && HEADSTART_SPACESHIP
template <class Base>
[[nodiscard]] constexpr auto
operator<=>(const container_functions<Base, true> &a,
            const container_functions<Base, true> &b)
    -> order_of<typename Base::value_type, typename Base::value_type> {
  return headstart::lexicographical_compare_three_way(
      a.begin(), a.end(), b.begin(), b.end(), by_order());
}
#endif

/// A sequence has emplace_back(args...), emplace(where, args...),
/// erase(first, last), insert(where, count, value), assign(count, value), and
/// for this layer append_from(first, last), insert_from(where, first, last) and
/// assign_from(first, last), where the end may have a type of its own.
template <class Base>
class sequence_functions : public container_functions<Base, true> {
  using base = container_functions<Base, true>;

public:
  using typename base::const_iterator;
  using typename base::iterator;
  using typename base::value_type;

  /// The first element, which has to be there.
  [[nodiscard]] constexpr value_type &front() noexcept {
    HEADSTART_EXPECT(!this->empty(), "front() of an empty container");
    return *this->begin();
  }
  [[nodiscard]] constexpr const value_type &front() const noexcept {
    HEADSTART_EXPECT(!this->empty(), "front() of an empty container");
    return *this->begin();
  }
  /// The last element, which has to be there.
  [[nodiscard]] constexpr value_type &back() noexcept {
    HEADSTART_EXPECT(!this->empty(), "back() of an empty container");
    iterator last = this->end();
    return *--last;
  }
  [[nodiscard]] constexpr const value_type &back() const noexcept {
    HEADSTART_EXPECT(!this->empty(), "back() of an empty container");
    const_iterator last = this->end();
    return *--last;
  }

  /// Adds an element at the end.
  constexpr void push_back(const value_type &value) {
    this->emplace_back(value);
  }
  constexpr void push_back(value_type &&value) {
    this->emplace_back(static_cast<value_type &&>(value));
  }
  /// Adds the elements of a range at the end.
  template <class Range, if_range_of<Range, value_type> = 0>
  constexpr void append_range(Range &&range) {
    this->append_from(headstart::begin(range), headstart::end(range));
  }

  using base::insert;
  /// Adds elements in front of the one at `where`, and gives the place of the
  /// first new one.
  constexpr iterator insert(const_iterator where, const value_type &value) {
    return this->emplace(where, value);
  }
  constexpr iterator insert(const_iterator where, value_type &&value) {
    return this->emplace(where, static_cast<value_type &&>(value));
  }
  template <class From, if_reads<From> = 0>
  constexpr iterator insert(const_iterator where, From first, From last) {
    return this->insert_from(where, first, last);
  }
  constexpr iterator insert(const_iterator where,
                            std::initializer_list<value_type> list) {
    return this->insert_from(where, list.begin(), list.end());
  }
  template <class Range, if_range_of<Range, value_type> = 0>
  constexpr iterator insert_range(const_iterator where, Range &&range) {
    return this->insert_from(where, headstart::begin(range),
                             headstart::end(range));
  }

  using base::assign;
  /// Takes these elements in place of the old ones.
  template <class From, if_reads<From> = 0>
  constexpr void assign(From first, From last) {
    this->assign_from(first, last);
  }
  constexpr void assign(std::initializer_list<value_type> list) {
    this->assign_from(list.begin(), list.end());
  }
  template <class Range, if_range_of<Range, value_type> = 0>
  constexpr void assign_range(Range &&range) {
    this->assign_from(headstart::begin(range), headstart::end(range));
  }

  using base::erase;
  /// Takes one element away, and gives the place of the next one.
  constexpr iterator erase(const_iterator where) {
    const_iterator next = where;
    ++next;
    return this->erase(where, next);
  }
};

} // namespace detail

/// Takes away all elements that are equal to a value or pass a test, and says
/// how many there were.
template <class Base, class U>
constexpr typename Base::size_type erase(detail::sequence_functions<Base> &from,
                                         const U &value) {
  const auto old = from.size();
  from.erase(headstart::remove(from.begin(), from.end(), value), from.end());
  return old - from.size();
}
template <class Base, class Predicate>
constexpr typename Base::size_type
erase_if(detail::sequence_functions<Base> &from, Predicate passes) {
  const auto old = from.size();
  from.erase(headstart::remove_if(from.begin(), from.end(), passes),
             from.end());
  return old - from.size();
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

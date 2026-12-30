#ifndef HEADSTART_DETAIL_CONTAINER_HPP
#define HEADSTART_DETAIL_CONTAINER_HPP

#include "allocator_traits.hpp"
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
/// What containers have in common. Each of these layers stands on the one
/// before it:
///
///     basic_container        names of types, empty(), cbegin() and cend()
///     container              swap(), max_size(), allocators
///     ordered_container      ==, <, <=> and the others, element by element
///     reversible_container   rbegin() and rend()
///     sequence               push_back(), insert(), assign() and others, in
///                            all the forms that stand for one or two of them
///
/// A container derives from the last one that fits, and names itself as Self.
/// It has begin(), end(), size() and clear(). One that keeps its elements in
/// other containers names void as its allocator, and needs no more. All others
/// have for these layers:
///
///     alloc_                 its allocator
///     give_back()            ends all elements and gives the memory back
///     swap_elements(other)   exchanges everything but the allocators
///     copy_elements(other)   becomes equal to another one
///     move_elements(other)   the same, and moves from each element

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

template <class Self, class T, class It, class ConstIt> class basic_container {
public:
  using value_type = T;
  using reference = T &;
  using const_reference = const T &;
  using iterator = It;
  using const_iterator = ConstIt;

  /// Whether there are no elements.
  [[nodiscard]] constexpr bool empty() const noexcept {
    return self().begin() == self().end();
  }
  /// The first element and the place behind the last one, only to read.
  [[nodiscard]] constexpr const_iterator cbegin() const noexcept {
    return self().begin();
  }
  [[nodiscard]] constexpr const_iterator cend() const noexcept {
    return self().end();
  }

protected:
  // Only a container can use it, as it asks for the members of one.
  // NOLINTNEXTLINE(bugprone-crtp-constructor-accessibility)
  basic_container() = default;

  [[nodiscard]] constexpr Self &self() noexcept {
    return static_cast<Self &>(*this);
  }
  [[nodiscard]] constexpr const Self &self() const noexcept {
    return static_cast<const Self &>(*this);
  }
};

template <class Self, class T, class Alloc, class It, class ConstIt>
class container : public basic_container<Self, T, It, ConstIt> {
  using traits = allocator_traits<Alloc>;
  static constexpr bool swaps_quietly =
      traits::propagate_on_container_swap::value ||
      traits::is_always_equal::value;

protected:
  using basic_container<Self, T, It, ConstIt>::self;

public:
  using allocator_type = Alloc;
  using size_type = typename traits::size_type;
  using difference_type = typename traits::difference_type;
  using pointer = typename traits::pointer;
  using const_pointer = typename traits::const_pointer;

  /// How many elements there could be, if there were memory without end.
  [[nodiscard]] constexpr size_type max_size() const noexcept {
    const auto most =
        allocator_traits<decltype(self().alloc_)>::max_size(self().alloc_);
    const auto countable = static_cast<size_type>(-1) / 2;
    return most < countable ? most : countable;
  }
  [[nodiscard]] constexpr allocator_type get_allocator() const noexcept {
    return allocator_type(self().alloc_);
  }

  /// Exchanges the elements of two containers without a move of any of them.
  constexpr void swap(Self &other) noexcept(swaps_quietly) {
    if constexpr (traits::propagate_on_container_swap::value) {
      detail::swap_values(self().alloc_, other.alloc_);
    }
    self().swap_elements(other);
  }

protected:
  // Only a container can use it, as it asks for the members of one.
  // NOLINTNEXTLINE(bugprone-crtp-constructor-accessibility)
  container() = default;

  /// Keeps a function out that needs a U of these arguments if there can't be
  /// one. Here nobody knows, because an allocator may add some of its own.
  template <class /*U*/, class... /*Args*/> using if_makes = int;

  /// What `self = other` does.
  constexpr Self &assign_copy(const Self &other) {
    if (__builtin_addressof(self()) == __builtin_addressof(other)) {
      return self();
    }
    if constexpr (traits::propagate_on_container_copy_assignment::value) {
      if (!this->shares_memory_with(other)) {
        // The new allocator can't give back the old memory, so both stay until
        // the copy is there.
        Self copy(other, other.get_allocator());
        detail::swap_values(self().alloc_, copy.alloc_);
        self().swap_elements(copy);
        return self();
      }
      self().alloc_ = other.alloc_;
    }
    self().copy_elements(other);
    return self();
  }
  /// What `self = move(other)` does.
  constexpr Self &assign_moved(Self &other) {
    if constexpr (traits::propagate_on_container_move_assignment::value) {
      self().give_back();
      self().alloc_ = static_cast<decltype(self().alloc_) &&>(other.alloc_);
      self().swap_elements(other);
    } else if (this->shares_memory_with(other)) {
      self().give_back();
      self().swap_elements(other);
    } else {
      self().move_elements(other);
    }
    return self();
  }
  /// Whether this one can give back what the other one has allocated.
  [[nodiscard]] constexpr bool
  shares_memory_with([[maybe_unused]] const Self &other) const noexcept {
    if constexpr (traits::is_always_equal::value) {
      return true;
    } else {
      return self().alloc_ == other.alloc_;
    }
  }
};
template <class Self, class T, class It, class ConstIt>
class container<Self, T, void, It, ConstIt>
    : public basic_container<Self, T, It, ConstIt> {
protected:
  template <class U, class... Args>
  using if_makes = enable_if_t<__is_constructible(U, Args...), int>;
};

template <class Self, class T, class Alloc, class It, class ConstIt>
class ordered_container : public container<Self, T, Alloc, It, ConstIt> {};

/// Whether a container knows how many elements it has.
template <class C, class = void> inline constexpr bool knows_size = false;
template <class C>
inline constexpr bool
    knows_size<C, void_t<decltype(declval<const C &>().size())>> = true;

template <class Self, class... Rest>
[[nodiscard]] constexpr bool
operator==(const ordered_container<Self, Rest...> &a,
           const ordered_container<Self, Rest...> &b) {
  const auto &left = static_cast<const Self &>(a);
  const auto &right = static_cast<const Self &>(b);
  if constexpr (knows_size<Self>) {
    return left.size() == right.size() &&
           headstart::equal(left.begin(), left.end(), right.begin());
  } else {
    return headstart::equal(left.begin(), left.end(), right.begin(),
                            right.end());
  }
}
template <class Self, class... Rest>
[[nodiscard]] constexpr bool
operator<(const ordered_container<Self, Rest...> &a,
          const ordered_container<Self, Rest...> &b) {
  const auto &left = static_cast<const Self &>(a);
  const auto &right = static_cast<const Self &>(b);
  return headstart::lexicographical_compare(left.begin(), left.end(),
                                            right.begin(), right.end());
}
HEADSTART_RELATIONS(ordered_container);
#if HEADSTART_CONCEPTS && HEADSTART_SPACESHIP
template <class Self, class T, class... Rest>
[[nodiscard]] constexpr auto
operator<=>(const ordered_container<Self, T, Rest...> &a,
            const ordered_container<Self, T, Rest...> &b) -> order_of<T, T> {
  const auto &left = static_cast<const Self &>(a);
  const auto &right = static_cast<const Self &>(b);
  return headstart::lexicographical_compare_three_way(
      left.begin(), left.end(), right.begin(), right.end(), by_order());
}
#endif

template <class Self, class T, class Alloc, class It, class ConstIt>
class reversible_container
    : public ordered_container<Self, T, Alloc, It, ConstIt> {
public:
  using reverse_iterator = headstart::reverse_iterator<It>;
  using const_reverse_iterator = headstart::reverse_iterator<ConstIt>;

  /// The last element and the place before the first one, for a walk from the
  /// back to the front.
  [[nodiscard]] constexpr reverse_iterator rbegin() noexcept {
    return reverse_iterator(this->self().end());
  }
  [[nodiscard]] constexpr const_reverse_iterator rbegin() const noexcept {
    return const_reverse_iterator(this->self().end());
  }
  [[nodiscard]] constexpr reverse_iterator rend() noexcept {
    return reverse_iterator(this->self().begin());
  }
  [[nodiscard]] constexpr const_reverse_iterator rend() const noexcept {
    return const_reverse_iterator(this->self().begin());
  }
  [[nodiscard]] constexpr const_reverse_iterator crbegin() const noexcept {
    return rbegin();
  }
  [[nodiscard]] constexpr const_reverse_iterator crend() const noexcept {
    return rend();
  }
};

/// The iterator of a range, and what it leads to.
template <class Range>
using range_iterator = decltype(headstart::begin(declval<Range &>()));
template <class Range> using range_value = iter_value<range_iterator<Range>>;
/// Keeps a function out for all but ranges whose elements become a T.
template <class Range, class T>
using if_range_of =
    enable_if_t<is_convertible_v<iter_reference<range_iterator<Range>>, T>,
                int>;
// Functions and no specialisation, because a container may have an allocate()
// that is private, and GCC 10 takes that for an error there.
template <class A, if_allocator<A> = 0> true_type asks_for_allocator(int);
template <class A> false_type asks_for_allocator(long);
template <class A>
inline constexpr bool is_allocator =
    decltype(detail::asks_for_allocator<A>(0))::value;
/// Keeps a deduction guide out if a comparison, a hash or a container is an
/// allocator.
template <class... F>
using if_no_allocator = enable_if_t<!(is_allocator<F> || ...), int>;

/// A sequence has emplace_back(args...), emplace(where, args...),
/// erase(first, last), insert(where, count, value), assign(count, value), and
/// for this layer append_from(first, last), insert_from(where, first, last) and
/// assign_from(first, last), where the end may have a type of its own.
template <class Self, class T, class Alloc, class It, class ConstIt>
class sequence : public reversible_container<Self, T, Alloc, It, ConstIt> {
public:
  /// The first element, which has to be there.
  [[nodiscard]] constexpr T &front() noexcept {
    HEADSTART_EXPECT(!this->empty(), "front() of an empty container");
    return *this->self().begin();
  }
  [[nodiscard]] constexpr const T &front() const noexcept {
    HEADSTART_EXPECT(!this->empty(), "front() of an empty container");
    return *this->self().begin();
  }
  /// The last element, which has to be there.
  [[nodiscard]] constexpr T &back() noexcept {
    HEADSTART_EXPECT(!this->empty(), "back() of an empty container");
    It last = this->self().end();
    return *--last;
  }
  [[nodiscard]] constexpr const T &back() const noexcept {
    HEADSTART_EXPECT(!this->empty(), "back() of an empty container");
    ConstIt last = this->self().end();
    return *--last;
  }

  /// Adds an element at the end.
  constexpr void push_back(const T &value) { this->self().emplace_back(value); }
  constexpr void push_back(T &&value) {
    this->self().emplace_back(static_cast<T &&>(value));
  }
  /// Adds the elements of a range at the end.
  template <class Range, if_range_of<Range, T> = 0>
  constexpr void append_range(Range &&range) {
    this->self().append_from(headstart::begin(range), headstart::end(range));
  }

  /// Adds elements in front of the one at `where`, and gives the place of the
  /// first new one.
  constexpr It insert(ConstIt where, const T &value) {
    return this->self().emplace(where, value);
  }
  constexpr It insert(ConstIt where, T &&value) {
    return this->self().emplace(where, static_cast<T &&>(value));
  }
  template <class From, if_reads<From> = 0>
  constexpr It insert(ConstIt where, From first, From last) {
    return this->self().insert_from(where, first, last);
  }
  constexpr It insert(ConstIt where, std::initializer_list<T> list) {
    return this->self().insert_from(where, list.begin(), list.end());
  }
  template <class Range, if_range_of<Range, T> = 0>
  constexpr It insert_range(ConstIt where, Range &&range) {
    return this->self().insert_from(where, headstart::begin(range),
                                    headstart::end(range));
  }

  /// Takes these elements in place of the old ones.
  template <class From, if_reads<From> = 0>
  constexpr void assign(From first, From last) {
    this->self().assign_from(first, last);
  }
  constexpr void assign(std::initializer_list<T> list) {
    this->self().assign_from(list.begin(), list.end());
  }
  template <class Range, if_range_of<Range, T> = 0>
  constexpr void assign_range(Range &&range) {
    this->self().assign_from(headstart::begin(range), headstart::end(range));
  }

  /// Takes one element away, and gives the place of the next one.
  constexpr It erase(ConstIt where) {
    ConstIt next = where;
    ++next;
    return this->self().erase(where, next);
  }

protected:
  constexpr void copy_elements(const Self &other) {
    this->self().assign_from(other.begin(), other.end());
  }
  constexpr void move_elements(Self &other) {
    this->self().clear();
    for (T &value : other) {
      this->self().emplace_back(static_cast<T &&>(value));
    }
  }
};

} // namespace detail

/// Takes away all elements that are equal to a value or pass a test, and says
/// how many there were.
template <class Self, class... Rest, class U>
constexpr typename Self::size_type erase(detail::sequence<Self, Rest...> &from,
                                         const U &value) {
  auto &self = static_cast<Self &>(from);
  const auto old = self.size();
  self.erase(headstart::remove(self.begin(), self.end(), value), self.end());
  return old - self.size();
}
template <class Self, class... Rest, class Predicate>
constexpr typename Self::size_type
erase_if(detail::sequence<Self, Rest...> &from, Predicate passes) {
  auto &self = static_cast<Self &>(from);
  const auto old = self.size();
  self.erase(headstart::remove_if(self.begin(), self.end(), passes),
             self.end());
  return old - self.size();
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

#ifndef HEADSTART_DETAIL_NODE_HPP
#define HEADSTART_DETAIL_NODE_HPP

#include "allocator_traits.hpp"
#include "iterator_traits.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Nodes: elements that have a piece of memory of their own, so that they never
/// move. Lists, trees and hash tables differ in the links in front of them.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Links and an element. The allocator of the container makes the element and
/// ends it, so the node does neither. That also lets a constant make a node of
/// nothing, whatever the element is, which is how it gets memory.
template <class Links, class T> struct node : Links {
  using links = Links;
  union {
    T value;
  };
#if HEADSTART_MSVC
  using ended = end_is_written<T>; // See destructible.hpp.
#endif

  HEADSTART_CONSTEXPR20 node() noexcept {}
  HEADSTART_CONSTEXPR20 ~node() {}
  node(const node &) = delete;
  node &operator=(const node &) = delete;
};

/// The memory of one node, which goes back to its allocator unless somebody
/// takes it.
template <class Alloc> struct node_memory {
  using node_type = typename Alloc::value_type;
  using traits = allocator_traits<Alloc>;
  Alloc &alloc;
  node_type *place;

  explicit HEADSTART_CONSTEXPR20 node_memory(Alloc &with)
      : alloc(with), place(headstart::to_address(traits::allocate(with, 1))) {
    detail::make(place);
  }
  HEADSTART_CONSTEXPR20 node_memory(Alloc &with, node_type *old) noexcept
      : alloc(with), place(old) {}
  node_memory(const node_memory &) = delete;
  node_memory &operator=(const node_memory &) = delete;
  HEADSTART_CONSTEXPR20 ~node_memory() {
    if (place != nullptr) {
      using pointer = typename traits::pointer;
      detail::unmake(*place);
      traits::deallocate(alloc, pointer_traits<pointer>::pointer_to(*place), 1);
    }
  }
};

/// Makes a node with an element of these arguments. Who calls it owns the node
/// and has to link it at once. If the element can't be made, nothing is left.
template <class Alloc, class... Args>
[[nodiscard]] HEADSTART_CONSTEXPR20 typename Alloc::value_type *
make_node(Alloc &alloc, Args &&...args) {
  node_memory<Alloc> memory(alloc);
  auto *const node = memory.place;
  allocator_traits<Alloc>::construct(alloc, __builtin_addressof(node->value),
                                     static_cast<Args &&>(args)...);
  memory.place = nullptr;
  return node;
}
/// Ends a node that no other one leads to any more, with its element.
template <class Alloc>
HEADSTART_CONSTEXPR20 void free_node(Alloc &alloc,
                                     typename Alloc::value_type *node) {
  const node_memory<Alloc> memory(alloc, node);
  allocator_traits<Alloc>::destroy(alloc, __builtin_addressof(node->value));
}

/// Stands for an argument that nobody can give.
struct no_iterator {
  no_iterator() = delete;
};

/// Whether the links of a node also know the way to the one before it.
template <class Links, class = void> inline constexpr bool goes_back = false;
template <class Links>
inline constexpr bool
    goes_back<Links, void_t<decltype(declval<Links &>().step_back())>> = true;

/// The place of a node. T is const if the iterator only reads. The links know
/// the way to the next one.
template <class Links, class T> class node_iterator {
public:
  using iterator_category =
      std_tag<goes_back<Links> ? level::bidirectional : level::forward>;
  using value_type = remove_cv_t<T>;
  using difference_type = ptrdiff_t;
  using pointer = T *;
  using reference = T &;

  constexpr node_iterator() noexcept : place_(nullptr) {}
  explicit constexpr node_iterator(Links *place) noexcept : place_(place) {}
  /// One that only reads can be made of one that also writes.
  constexpr node_iterator(
      const conditional_t<is_const_v<T>, node_iterator<Links, value_type>,
                          no_iterator> &other) noexcept
      : place_(other.place()) {}

  [[nodiscard]] constexpr T &operator*() const noexcept {
    return static_cast<node<Links, value_type> *>(place_)->value;
  }
  [[nodiscard]] constexpr T *operator->() const noexcept {
    return __builtin_addressof(**this);
  }
  constexpr node_iterator &operator++() noexcept {
    place_ = place_->step_forward();
    return *this;
  }
  constexpr node_iterator operator++(int) noexcept {
    const node_iterator old = *this;
    ++*this;
    return old;
  }
  template <class L = Links, enable_if_t<goes_back<L>, int> = 0>
  constexpr node_iterator &operator--() noexcept {
    place_ = place_->step_back();
    return *this;
  }
  template <class L = Links, enable_if_t<goes_back<L>, int> = 0>
  constexpr node_iterator operator--(int) noexcept {
    const node_iterator old = *this;
    --*this;
    return old;
  }
  [[nodiscard]] friend constexpr bool
  operator==(const node_iterator &a, const node_iterator &b) noexcept {
    return a.place_ == b.place_;
  }
  [[nodiscard]] friend constexpr bool
  operator!=(const node_iterator &a, const node_iterator &b) noexcept {
    return a.place_ != b.place_;
  }

  /// The node, for its container.
  [[nodiscard]] constexpr Links *place() const noexcept { return place_; }

private:
  Links *place_;
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

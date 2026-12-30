#ifndef HEADSTART_DETAIL_NODE_HANDLE_HPP
#define HEADSTART_DETAIL_NODE_HANDLE_HPP

#include "node.hpp"
#include "pair.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// An element that is in no container, with its node: extract() gives one, and
/// insert() takes it. So it gets into another container without a copy, and its
/// key can become another one.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// A node, or none, and the allocator that it came from, which is there only as
/// long as the node is.
template <class Links, class T, class Alloc> class node_owner {
public:
  using allocator_type = Alloc;
  using node = detail::node<Links, T>;
  using node_alloc =
      typename allocator_traits<Alloc>::template rebind_alloc<node>;

  HEADSTART_CONSTEXPR20 node_owner() noexcept : place_(nullptr) {}
  /// For a container. The node is its own, and in no container any more.
  HEADSTART_CONSTEXPR20 node_owner(node *place, const node_alloc &from) noexcept
      : place_(place) {
    detail::make(__builtin_addressof(alloc), from);
  }
  HEADSTART_CONSTEXPR20 node_owner(node_owner &&other) noexcept
      : place_(nullptr) {
    get_from(other);
  }
  HEADSTART_CONSTEXPR20 node_owner &operator=(node_owner &&other) noexcept {
    const node_owner old(static_cast<node_owner &&>(*this));
    get_from(other);
    return *this;
  }
  HEADSTART_CONSTEXPR20 ~node_owner() {
    if (place_ != nullptr) {
      detail::free_node(alloc, place_);
      detail::unmake(alloc);
    }
  }

  /// Whether there is an element.
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool empty() const noexcept {
    return place_ == nullptr;
  }
  explicit HEADSTART_CONSTEXPR20 operator bool() const noexcept {
    return place_ != nullptr;
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 allocator_type get_allocator() const {
    HEADSTART_EXPECT(place_ != nullptr, "the allocator of an empty node");
    return allocator_type(alloc);
  }
  HEADSTART_CONSTEXPR20 void swap(node_owner &other) noexcept {
    node_owner old(static_cast<node_owner &&>(other));
    other.get_from(*this);
    get_from(old);
  }

  /// For a container, which owns the node from now on.
  [[nodiscard]] HEADSTART_CONSTEXPR20 node *take() noexcept {
    node *const given = place_;
    place_ = nullptr;
    detail::unmake(alloc);
    return given;
  }
  /// The element, which has to be there.
  [[nodiscard]] HEADSTART_CONSTEXPR20 T &element() const noexcept {
    HEADSTART_EXPECT(place_ != nullptr, "the element of an empty node");
    return place_->value;
  }

private:
  /// Takes the node of another one. This one has none.
  HEADSTART_CONSTEXPR20 void get_from(node_owner &other) noexcept {
    if (other.place_ != nullptr) {
      detail::make(__builtin_addressof(alloc),
                   static_cast<node_alloc &&>(other.alloc));
      place_ = other.take();
    }
  }

  node *place_;
  union {
    node_alloc alloc;
  };
};

/// The node of a set, whose element can be changed here.
template <class Links, class T, class Alloc>
class set_node : public node_owner<Links, T, Alloc> {
public:
  using node_owner<Links, T, Alloc>::node_owner;
  using value_type = T;

  [[nodiscard]] HEADSTART_CONSTEXPR20 value_type &value() const {
    return this->element();
  }
  friend HEADSTART_CONSTEXPR20 void swap(set_node &a, set_node &b) noexcept {
    a.swap(b);
  }
};
/// The node of a map, whose key can be changed here, but not in a constant.
template <class Links, class T, class Alloc>
class map_node : public node_owner<Links, T, Alloc> {
public:
  using node_owner<Links, T, Alloc>::node_owner;
  using key_type = remove_cv_t<typename T::first_type>;
  using mapped_type = typename T::second_type;

  [[nodiscard]] HEADSTART_CONSTEXPR20 key_type &key() const {
    return const_cast<key_type &>(this->element().first);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 mapped_type &mapped() const {
    return this->element().second;
  }
  friend HEADSTART_CONSTEXPR20 void swap(map_node &a, map_node &b) noexcept {
    a.swap(b);
  }
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

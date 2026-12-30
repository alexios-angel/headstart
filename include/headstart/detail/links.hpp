#ifndef HEADSTART_DETAIL_LINKS_HPP
#define HEADSTART_DETAIL_LINKS_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The links of a list. Its nodes are a ring:
///
///     end <-> first <-> second <-> ... <-> last <-> end
///
/// `end` is in the container and has no element. So every node has two
/// neighbors, and no function has to ask for the first or the last one. Nothing
/// here knows what an element is, so a program has this code only once.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

struct list_links {
  list_links *before;
  list_links *after;

  // The names that an iterator knows, see node.hpp.
  [[nodiscard]] constexpr list_links *step_forward() const noexcept {
    return after;
  }
  [[nodiscard]] constexpr list_links *step_back() const noexcept {
    return before;
  }
};

/// Makes two nodes neighbors.
constexpr void join(list_links *before, list_links *after) noexcept {
  before->after = after;
  after->before = before;
}
/// Makes a ring of nothing but its end.
constexpr void close_ring(list_links &end) noexcept {
  detail::join(&end, &end);
}
/// Puts a new node in front of another one.
constexpr void link_node(list_links *where, list_links *node) noexcept {
  detail::join(where->before, node);
  detail::join(node, where);
}
/// Takes a node out of its ring. It keeps its links.
constexpr void unlink_node(const list_links *node) noexcept {
  detail::join(node->before, node->after);
}
/// Moves the nodes from `first` on, up to the one before `last`, to the place
/// in front of `where`, which may be in another ring but isn't one of them.
constexpr void move_nodes(list_links *where, list_links *first,
                          list_links *last) noexcept {
  if (first == last) {
    return;
  }
  list_links *const back = last->before;
  detail::join(first->before, last);
  detail::join(where->before, first);
  detail::join(back, where);
}
/// Tells the neighbors of an end that it is here now, and not where it was.
constexpr void settle_ring(list_links &end, const list_links *was) noexcept {
  if (end.after == was) {
    detail::close_ring(end);
  } else {
    detail::join(end.before, &end);
    detail::join(&end, end.after);
  }
}
/// Exchanges the nodes of two rings.
constexpr void swap_rings(list_links &a, list_links &b) noexcept {
  const list_links old = a;
  a = b;
  b = old;
  detail::settle_ring(a, &b);
  detail::settle_ring(b, &a);
}
/// Turns a ring round.
constexpr void reverse_ring(list_links &end) noexcept {
  list_links *node = &end;
  do {
    list_links *const next = node->after;
    node->after = node->before;
    node->before = next;
    node = next;
  } while (node != &end);
}

/// For the time in which only the ways forward of a ring are right, or only the
/// ways back. Whatever happens, both are right when it goes.
struct ring_repair {
  list_links &end;
  bool forward_is_right = false;

  explicit HEADSTART_CONSTEXPR20 ring_repair(list_links &of) noexcept
      : end(of) {}
  ring_repair(const ring_repair &) = delete;
  ring_repair &operator=(const ring_repair &) = delete;
  HEADSTART_CONSTEXPR20 ~ring_repair() {
    list_links *node = &end;
    do {
      if (forward_is_right) {
        node->after->before = node;
        node = node->after;
      } else {
        node->before->after = node;
        node = node->before;
      }
    } while (node != &end);
  }
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

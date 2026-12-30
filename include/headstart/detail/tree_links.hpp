#ifndef HEADSTART_DETAIL_TREE_LINKS_HPP
#define HEADSTART_DETAIL_TREE_LINKS_HPP

#include "unforeseen.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The links of a tree that is sorted, and what keeps it flat. Nothing here
/// knows what an element is, so a program has this code only once. The
/// functions are templates because a compiler reads one that nobody calls in
/// half the time.
///
/// It is a red-black tree. No red node has a red child, and each way from the
/// root down to a missing child meets as many black nodes. So no way is more
/// than twice as long as another one.
///
/// Where a child is missing there is a thread: the way to the neighbor on that
/// side, which is somewhere above.
///
///            20
///           /  \         10 has no child on its right, so that way leads to
///         10    30       its neighbor 20. The last one leads to the end.
///
/// So the next element is one step away for half of all nodes, and a search
/// has the neighbors of a place as soon as it has the place.
///
/// The end is a node, too, but in the container and without an element. It
/// has the root as its parent, and the last and the first element where others
/// have their children. So the elements are a ring, as those of a list are. It
/// is the only node whose child on side 0 is a thread, and that on side 1 none.
/// So a walk along the threads on side 1 ends there.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

// An element may begin behind the flags of its node, where memory would be
// lost otherwise. That needs a base for the rest.
struct tree_links;
struct tree_ways {
  tree_links *child[2]; ///< On side 0 are smaller elements, on 1 greater ones.
  tree_links *parent;
};
struct tree_links : tree_ways {
  bool thread[2]; ///< Whether child[side] is a thread.
  bool red;

  /// The nearest node on this side, in the order of the elements.
  [[nodiscard]] constexpr tree_links *neighbor(int side) const noexcept {
    tree_links *at = child[side];
    if (!thread[side]) {
      while (!at->thread[1 - side]) {
        at = at->child[1 - side];
      }
    }
    return at;
  }
  // The names that an iterator knows, see node.hpp.
  [[nodiscard]] constexpr tree_links *step_forward() const noexcept {
    return neighbor(1);
  }
  [[nodiscard]] constexpr tree_links *step_back() const noexcept {
    return neighbor(0);
  }

  /// child[side], for a side that nobody can foresee.
  [[nodiscard]] HEADSTART_CONSTEXPR20 tree_links *
  child_unforeseen(int side) const noexcept {
    return detail::unforeseen(side != 0, detail::load_now(child[1]),
                              detail::load_now(child[0]));
  }
};

/// Makes a tree of nothing but its end.
template <class Links> constexpr void close_tree(Links &end) noexcept {
  end.child[0] = &end;
  end.child[1] = &end;
  end.parent = nullptr;
}
/// Tells the first node, the last one and the root that their end is here now.
template <class Links> constexpr void settle_tree(Links &end) noexcept {
  if (end.parent == nullptr) {
    detail::close_tree(end);
  } else {
    end.child[0]->child[1] = &end;
    end.child[1]->child[0] = &end;
    end.parent->parent = &end;
  }
}
/// Exchanges the nodes of two trees.
template <class Links> constexpr void swap_trees(Links &a, Links &b) noexcept {
  const Links old = a;
  a = b;
  b = old;
  detail::settle_tree(a);
  detail::settle_tree(b);
}

/// On which side of its parent a node is.
template <class Links>
[[nodiscard]] constexpr int side_of(const Links *node) noexcept {
  return node->parent->child[1] == node ? 1 : 0;
}
template <class Links>
[[nodiscard]] constexpr bool has_red(const Links *node, int side) noexcept {
  return !node->thread[side] && node->child[side]->red;
}
/// Lets the parent of one node have another one in its place.
template <class Links>
constexpr void replace_child(Links &end, const Links *old,
                             Links *now) noexcept {
  Links *const up = old->parent;
  if (up == &end) {
    end.parent = now;
  } else {
    up->child[detail::side_of(old)] = now;
  }
  now->parent = up;
}
/// Puts the child on this side in the place of its parent, which becomes its
/// child on the other side. The order stays.
template <class Links>
constexpr void rotate(Links &end, Links *top, int side) noexcept {
  Links *const up = top->child[side];
  if (up->thread[1 - side]) {
    top->thread[side] = true; // It leads to `up` already.
    up->thread[1 - side] = false;
  } else {
    top->child[side] = up->child[1 - side];
    top->child[side]->parent = top;
  }
  detail::replace_child(end, top, up);
  up->child[1 - side] = top;
  top->parent = up;
}

/// Puts a node without children below `up`, on a side where no child is. In an
/// empty tree `up` is the end.
template <class Links>
constexpr void hang(Links &end, Links *up, int side, Links *node) noexcept {
  Links *const next = up->child[side];
  node->child[side] = next;
  node->child[1 - side] = up;
  node->thread[0] = true;
  node->thread[1] = true;
  node->parent = up;
  up->child[side] = node;
  if (next == &end) {
    end.child[1 - side] = node;
  }
  if (up == &end) {
    end.parent = node;
  } else {
    up->thread[side] = false;
  }
}
/// Adds a node, which is red at first. If its parent is red, too, one of the
/// two rules is broken, which is mended from there on up.
template <class Links>
constexpr void link_node(Links &end, Links *up, int side,
                         Links *node) noexcept {
  detail::hang(end, up, side, node);
  node->red = true;
  while (up->red && detail::has_red(up->parent, 0) &&
         detail::has_red(up->parent, 1)) {
    // Both give their red to the node above, so only that one may be wrong.
    node = up->parent;
    node->child[0]->red = false;
    node->child[1]->red = false;
    node->red = true;
    up = node->parent;
  }
  if (up->red) {
    Links *const top = up->parent;
    side = detail::side_of(up);
    if (detail::side_of(node) != side) {
      detail::rotate(end, up, 1 - side);
      up = node;
    }
    up->red = false;
    top->red = true;
    detail::rotate(end, top, side);
  }
  end.parent->red = false;
}

/// Gives this side of a node one more black node. The other side can do without
/// it, because its uppermost node is black and has a red child.
template <class Links>
constexpr void take_from_other(Links &end, Links *up, int side) noexcept {
  Links *other = up->child[1 - side];
  if (!detail::has_red(other, 1 - side)) {
    detail::rotate(end, other, side);
    other = up->child[1 - side];
  }
  other->red = up->red;
  other->child[1 - side]->red = false;
  up->red = false;
  detail::rotate(end, up, 1 - side);
}
/// Mends a tree in which there is one black node too few below `up` on this
/// side.
template <class Links>
constexpr void lift(Links &end, Links *up, int side) noexcept {
  while (true) {
    Links *other = up->child[1 - side];
    if (other->red) {
      other->red = false;
      up->red = true;
      detail::rotate(end, up, 1 - side);
      other = up->child[1 - side];
    }
    if (detail::has_red(other, 0) || detail::has_red(other, 1)) {
      detail::take_from_other(end, up, side);
      return;
    }
    // The other side gives one up, too. Then one is missing below its parent.
    other->red = true;
    if (up->red || up->parent == &end) {
      up->red = false;
      return;
    }
    side = detail::side_of(up);
    up = up->parent;
  }
}
/// Lets a node with two children and the next one, which has none on its left,
/// change places. The order is wrong until the node goes, and its child still
/// has the old parent.
template <class Links>
constexpr void exchange_with_next(Links &end, Links *node) noexcept {
  Links *const next = node->neighbor(1);
  node->neighbor(0)->child[1] = next;
  Links *const up = next->parent;
  const Links old = *next;
  detail::replace_child(end, node, next);
  next->child[0] = node->child[0];
  next->child[0]->parent = next;
  if (up == node) {
    next->child[1] = node;
    node->parent = next;
  } else {
    next->child[1] = node->child[1];
    next->child[1]->parent = next;
    up->child[0] = node;
    node->parent = up;
  }
  next->thread[0] = false;
  next->thread[1] = false;
  next->red = node->red;

  node->child[0] = next;
  node->child[1] = old.child[1];
  node->thread[0] = true;
  node->thread[1] = old.thread[1];
  node->red = old.red;
}
/// Takes a node out of its tree.
template <class Links>
constexpr void unlink_node(Links &end, Links *node) noexcept {
  if (!node->thread[0] && !node->thread[1]) {
    detail::exchange_with_next(end, node);
  }
  if (node->thread[0] && node->thread[1]) {
    Links *const up = node->parent;
    if (up == &end) {
      detail::close_tree(end);
      return;
    }
    const int side = detail::side_of(node);
    Links *const next = node->child[side];
    up->child[side] = next;
    up->thread[side] = true;
    if (next == &end) {
      end.child[1 - side] = up;
    }
    if (!node->red) {
      detail::lift(end, up, side);
    }
    return;
  }
  // An only child is red and has no children itself.
  const int side = node->thread[0] ? 1 : 0;
  Links *const child = node->child[side];
  child->child[1 - side] = node->child[1 - side];
  if (node->child[1 - side] == &end) {
    end.child[side] = child;
  }
  child->red = false;
  detail::replace_child(end, node, child);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif

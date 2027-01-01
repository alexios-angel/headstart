// Whether a tree keeps its rules, whatever happens to it.
#include "../trees.hpp"

namespace {
using links = headstart::detail::tree_links;

/// Goes through a tree by its real children only, and compares its threads and
/// colors with what it sees.
struct inspector {
  const links *last; ///< At first the end.
  headstart::size_t count = 0;

  HEADSTART_CONSTEXPR20 void visit(const links *node) {
    if (node->thread[0]) {
      CHECK(node->child[0] == last);
    }
    if (last->thread[1] || count == 0) {
      CHECK(last->child[1] == node);
    }
    last = node;
    ++count;
  }
  HEADSTART_CONSTEXPR20 int child(const links *node, int side) {
    if (node->thread[side]) {
      return 0;
    }
    const links *const below = node->child[side];
    CHECK(below->parent == node);
    CHECK(!(node->red && below->red));
    return height(below);
  }
  /// How many black nodes are on each way down.
  // NOLINTNEXTLINE(misc-no-recursion): the tree is flat.
  HEADSTART_CONSTEXPR20 int height(const links *node) {
    const int smaller = child(node, 0);
    visit(node);
    CHECK_EQ(smaller, child(node, 1));
    return smaller + (node->red ? 0 : 1);
  }
};
template <class C> HEADSTART_CONSTEXPR20 void is_sound(const C &all) {
  const links *const end = all.end().place();
  CHECK(!end->red);
  CHECK(end->thread[0] && !end->thread[1]);
  inspector now{end};
  if (const links *const root = end->parent; root != nullptr) {
    CHECK(root->parent == end);
    CHECK(!root->red);
    now.height(root);
  }
  CHECK_EQ(now.count, all.size());
  CHECK(end->child[0] == now.last);
  CHECK(now.last->child[1] == end);
}

/// Numbers in an order that looks like none.
struct dice {
  unsigned state = 1;
  constexpr int below(int end) {
    state = state * 1103515245U + 12345U;
    return static_cast<int>(state / 65536U % 32768U) % end;
  }
};
/// Adds and takes away elements with keys below `range`, and looks each time.
template <class C>
HEADSTART_CONSTEXPR20 void changes(const C &none, int steps, int range) {
  C all = none;
  dice numbers;
  for (int step = 0; step < steps; ++step) {
    const int key = numbers.below(range);
    if (numbers.below(100) < (step < steps / 2 ? 70 : 30)) {
      all.insert(element<C>(key));
    } else if (const auto at = all.lower_bound(key); at != all.end()) {
      all.erase(at);
    }
    is_sound(all);
  }
  const C copy = all;
  is_sound(copy);
  CHECK(copy == all);
  all.clear();
  is_sound(all);
}
} // namespace

CONSTEXPR_20_TEST(map, stays_flat) {
  with_each_tree([](const auto &none) { changes(none, 60, 30); });
}
TEST(map, stays_flat_for_a_long_time) {
  with_each_tree([](const auto &none) {
    changes(none, 20000, 60);
    changes(none, 5000, 1000);
  });
}

namespace {
/// Exchanges two numbers of a row, so that each order of it comes once. Says
/// whether there is another one.
constexpr bool next_order(int *row, int length) {
  int from = length - 1;
  while (from > 0 && row[from - 1] > row[from]) {
    --from;
  }
  if (from == 0) {
    return false;
  }
  int with = length - 1;
  while (row[with] < row[from - 1]) {
    --with;
  }
  headstart::detail::swap_values(row[from - 1], row[with]);
  for (int end = length - 1; from < end; ++from, --end) {
    headstart::detail::swap_values(row[from], row[end]);
  }
  return true;
}
void take_out_all(headstart::set<int> all, const int *order, int length) {
  for (int i = 0; i < length; ++i) {
    CHECK_EQ(all.erase(order[i]), 1U);
    is_sound(all);
  }
}
} // namespace
TEST(set, is_flat_after_each_order_of_changes) {
  int in[] = {0, 1, 2, 3, 4, 5, 6};
  do {
    headstart::set<int> all;
    for (const int key : in) {
      all.insert(key);
      is_sound(all);
    }
    take_out_all(all, in, 7);
  } while (next_order(in, 7));
  headstart::set<int> eight{3, 1, 6, 0, 2, 4, 5, 7};
  int out[] = {0, 1, 2, 3, 4, 5, 6, 7};
  do {
    take_out_all(eight, out, 8);
  } while (next_order(out, 8));
}

// In order, elements go to one end without a search, and still have to be flat.
CONSTEXPR_20_TEST(map, is_flat_when_keys_come_in_order) {
  with_each_tree([](auto &up) {
    auto down = up;
    using tree = decltype(down);
    for (int i = 0; i < 20; ++i) {
      up.insert(element<tree>(i));
      down.insert(element<tree>(19 - i));
      is_sound(up);
      is_sound(down);
    }
    CHECK(up == down);
  });
}

// A set of numbers needs no more memory than that of libstdc++, for example.
// Visual Studio puts nothing into the free bytes at the end of a base.
static_assert(sizeof(void *) != 8 ||
              sizeof(headstart::detail::node<links, int>) ==
                  (HEADSTART_MSVC ? 40 : 32));

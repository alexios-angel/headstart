#include "check.hpp"

#include <headstart/forward_list.hpp>
#include <headstart/type_traits.hpp>

#include <iterator>
#include <sstream>

namespace hs = headstart;

using ints = hs::forward_list<int>;

CONSTEXPR_20_TEST(forward_list, begins_empty) {
  const ints none;
  CHECK(none.empty());
  CHECK(none.begin() == none.end());
  CHECK(none.before_begin() != none.end());
  CHECK(none.max_size() > 1000U);
  static_assert(sizeof(none) == sizeof(void *));
  static_assert(hs::is_nothrow_default_constructible_v<ints>);
  static_assert(hs::is_nothrow_move_constructible_v<ints>);
  static_assert(hs::is_nothrow_move_assignable_v<ints>);
}

CONSTEXPR_20_TEST(forward_list, of_a_number_of_elements) {
  CHECK(ints(3) == ints{0, 0, 0});
  CHECK(ints(4, 7) == ints{7, 7, 7, 7});
  CHECK(ints(0).empty());
  CHECK(ints(0, 7).empty());
  const hs::forward_list<ints> deep(2, {1, 2});
  CHECK(deep == hs::forward_list<ints>{{1, 2}, {1, 2}});
}

CONSTEXPR_20_TEST(forward_list, of_a_range) {
  const short numbers[] = {1, 2, 3, 4};
  const ints from_pointers(numbers, numbers + 4);
  CHECK(from_pointers == ints{1, 2, 3, 4});
  const ints from_range(hs::from_range, numbers);
  CHECK(from_range == from_pointers);
  CHECK(ints(numbers, numbers).empty());
}

CONSTEXPR_20_TEST(forward_list, copies_and_moves) {
  ints first{1, 2, 3};
  const int *const place = &first.front();
  ints copy = first;
  CHECK(copy == first);
  CHECK(&copy.front() != place);
  ints moved = static_cast<ints &&>(first);
  CHECK(&moved.front() == place);
  CHECK(first.empty()); // NOLINT(bugprone-use-after-move)
  first = copy;
  CHECK(first == copy);
  copy = static_cast<ints &&>(moved);
  CHECK(&copy.front() == place);
  copy = {4, 5};
  CHECK(copy == ints{4, 5});
  const auto &itself = copy;
  copy = itself;
  CHECK(copy == ints{4, 5});
}

CONSTEXPR_20_TEST(forward_list, finds_its_type) {
  const short numbers[] = {1, 2};
  const hs::forward_list from_list{1, 2, 3};
  static_assert(hs::is_same_v<decltype(from_list), const ints>);
  const hs::forward_list pointers(numbers, numbers + 2);
  using shorts = const hs::forward_list<short>;
  static_assert(hs::is_same_v<decltype(pointers), shorts>);
  const hs::forward_list allocated(numbers, numbers + 2,
                                   hs::allocator<short>());
  static_assert(hs::is_same_v<decltype(allocated), shorts>);
  const hs::forward_list from_range(hs::from_range, from_list);
  static_assert(hs::is_same_v<decltype(from_range), const ints>);
  const hs::forward_list of_size(hs::size_t{2}, 'a');
  static_assert(hs::is_same_v<decltype(of_size), const hs::forward_list<char>>);
  CHECK(from_range == from_list);
  CHECK(allocated == pointers);
  CHECK(of_size == hs::forward_list<char>{'a', 'a'});
}

// It only runs, because a stream does.
TEST(forward_list, of_what_is_read_once) {
  std::istringstream text("1 2 3");
  using reader = std::istream_iterator<int>;
  ints all{reader(text), reader()};
  CHECK(all == ints{1, 2, 3});
  std::istringstream more("70 80 90");
  const auto at = all.insert_after(all.begin(), reader(more), reader());
  CHECK_EQ(*at, 90);
  CHECK(all == ints{1, 70, 80, 90, 2, 3});
  std::istringstream less("5 6");
  all.assign(reader(less), reader());
  CHECK(all == ints{5, 6});
}

// A type can have a list of itself.
namespace {
struct tree {
  int value = 0;
  hs::forward_list<tree> branches; // NOLINT(misc-no-recursion)
};
} // namespace
CONSTEXPR_20_TEST(forward_list, of_the_type_that_it_is_in) {
  tree root;
  root.branches.resize(2);
  root.branches.front().branches.push_front(tree{5, {}});
  const tree copy = root;
  CHECK_EQ(copy.branches.front().branches.front().value, 5);
}

// Elements can forbid to ask for an address, also for that of their list.
namespace {
struct secret {
  int value;
  template <class T> friend void operator&(T &&) = delete;
  friend constexpr bool operator<(const secret &a, const secret &b) {
    return a.value < b.value;
  }
};
} // namespace
CONSTEXPR_20_TEST(forward_list, of_what_forbids_addresses) {
  hs::forward_list<secret> all{{1}, {3}};
  hs::forward_list<secret> more{{2}};
  all.merge(more);
  more = all;
  more.splice_after(more.before_begin(), all, all.begin(), all.end());
  CHECK_EQ(all.front().value, 1);
  CHECK_EQ(more.front().value, 2);
}

// Neither made of nothing, nor copied, nor moved, nor assigned.
namespace {
struct fixed {
  int value;
  constexpr fixed(int a, int b) : value(a * b) {}
  fixed(const fixed &) = delete;
  fixed &operator=(const fixed &) = delete;
};
} // namespace
CONSTEXPR_20_TEST(forward_list, of_what_cant_move) {
  hs::forward_list<fixed> all;
  all.emplace_front(2, 3);
  CHECK_EQ(all.emplace_front(1, 1).value, 1);
  CHECK_EQ(all.emplace_after(all.begin(), 3, 3)->value, 9);
  all.reverse();
  all.sort([](const fixed &a, const fixed &b) { return a.value < b.value; });
  CHECK_EQ(all.front().value, 1);
  hs::forward_list<fixed> other(static_cast<hs::forward_list<fixed> &&>(all));
  all.splice_after(all.before_begin(), other, other.begin());
  CHECK_EQ(all.front().value, 6);
  CHECK_EQ(other.front().value, 1);
}

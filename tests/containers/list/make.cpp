#include "check.hpp"

#include <headstart/list.hpp>
#include <headstart/type_traits.hpp>
#include <headstart/vector.hpp>

#include <iterator>
#include <sstream>

namespace hs = headstart;

CONSTEXPR_20_TEST(list, begins_empty) {
  const hs::list<int> none;
  CHECK(none.empty());
  CHECK_EQ(none.size(), 0U);
  CHECK(none.begin() == none.end());
  static_assert(sizeof(none) == 3 * sizeof(void *));
  static_assert(hs::is_nothrow_default_constructible_v<hs::list<int>>);
  static_assert(hs::is_nothrow_move_constructible_v<hs::list<int>>);
  static_assert(hs::is_nothrow_move_assignable_v<hs::list<int>>);
}

CONSTEXPR_20_TEST(list, of_a_number_of_elements) {
  const hs::list<int> zeros(3);
  CHECK(zeros == hs::list<int>{0, 0, 0});
  const hs::list<int> sevens(4, 7);
  CHECK(sevens == hs::list<int>{7, 7, 7, 7});
  const hs::list<int> braces{4, 7};
  CHECK_EQ(braces.size(), 2U);
  CHECK(hs::list<int>(0).empty());
  CHECK(hs::list<int>(0, 7).empty());
  const hs::list<hs::list<int>> deep(2, {1, 2});
  CHECK_EQ(deep.back().back(), 2);
}

CONSTEXPR_20_TEST(list, of_a_range) {
  const short numbers[] = {1, 2, 3, 4};
  const hs::list<int> from_pointers(numbers, numbers + 4);
  CHECK(from_pointers == hs::list<int>{1, 2, 3, 4});
  const hs::list<int> backwards(from_pointers.rbegin(), from_pointers.rend());
  CHECK(backwards == hs::list<int>{4, 3, 2, 1});
  const hs::list<int> from_range(hs::from_range, numbers);
  CHECK(from_range == from_pointers);
  CHECK(hs::list<int>(numbers, numbers).empty());
}

CONSTEXPR_20_TEST(list, of_owners) {
  hs::list<hs::list<int>> all{{1, 2}, {3}};
  all.push_back(all.front());
  all.pop_front();
  CHECK_EQ(all.size(), 2U);
  CHECK_EQ(all.back().back(), 2);
}

// A list points to itself, and a vector that grows moves it.
CONSTEXPR_20_TEST(list, in_a_vector) {
  hs::vector<hs::list<int>> all(2);
  for (int i = 0; i < 9; ++i) {
    all.push_back({i, i + 1});
  }
  all[0].push_back(5);
  CHECK(all[1].begin() == all[1].end());
  CHECK_EQ(all[0].back(), 5);
  CHECK_EQ(all[10].back(), 9);
}

CONSTEXPR_20_TEST(list, copies_and_moves) {
  hs::list<int> first{1, 2, 3};
  const int *const place = &first.front();
  hs::list<int> copy = first;
  CHECK(copy == first);
  CHECK(&copy.front() != place);
  hs::list<int> moved = static_cast<hs::list<int> &&>(first);
  CHECK(&moved.front() == place);
  CHECK(first.empty()); // NOLINT(bugprone-use-after-move)
  CHECK(first.begin() == first.end());
  first = copy;
  CHECK(first == copy);
  copy = static_cast<hs::list<int> &&>(moved);
  CHECK(&copy.front() == place);
  copy = {4, 5};
  CHECK(copy == hs::list<int>{4, 5});
  const auto &itself = copy;
  copy = itself;
  CHECK(copy == hs::list<int>{4, 5});
  const hs::list<int> none = static_cast<hs::list<int> &&>(moved);
  CHECK(none.begin() == none.end());
}

CONSTEXPR_20_TEST(list, finds_its_type) {
  const short numbers[] = {1, 2};
  const hs::list from_list{1, 2, 3};
  static_assert(hs::is_same_v<decltype(from_list), const hs::list<int>>);
  const hs::list from_pointers(numbers, numbers + 2);
  static_assert(hs::is_same_v<decltype(from_pointers), const hs::list<short>>);
  const hs::list with_allocator(numbers, numbers + 2, hs::allocator<short>());
  static_assert(hs::is_same_v<decltype(with_allocator), const hs::list<short>>);
  const hs::list from_range(hs::from_range, from_list);
  static_assert(hs::is_same_v<decltype(from_range), const hs::list<int>>);
  const hs::list of_size(hs::size_t{2}, 'a');
  static_assert(hs::is_same_v<decltype(of_size), const hs::list<char>>);
  const hs::list copy(from_list);
  static_assert(hs::is_same_v<decltype(copy), const hs::list<int>>);
  CHECK_EQ(from_pointers.size() + of_size.size() + copy.size(), 7U);
  CHECK(with_allocator == from_pointers);
}

// It only runs, because a stream does.
TEST(list, of_what_is_read_once) {
  std::istringstream text("1 2 3 4 5");
  using reader = std::istream_iterator<int>;
  hs::list<int> all{reader(text), reader()};
  CHECK(all == hs::list<int>{1, 2, 3, 4, 5});
  std::istringstream more("70 80 90");
  const auto at = all.insert(++all.begin(), reader(more), reader());
  CHECK_EQ(*at, 70);
  CHECK(all == hs::list<int>{1, 70, 80, 90, 2, 3, 4, 5});
  std::istringstream less("5 6");
  all.assign(reader(less), reader());
  CHECK(all == hs::list<int>{5, 6});
}

// A type can have a list of itself.
namespace {
struct tree {
  int value = 0;
  hs::list<tree> branches; // NOLINT(misc-no-recursion)
};
} // namespace
CONSTEXPR_20_TEST(list, of_the_type_that_it_is_in) {
  tree root;
  root.branches.resize(2);
  root.branches.back().branches.push_back(tree{5, {}});
  const tree copy = root;
  CHECK_EQ(copy.branches.back().branches.front().value, 5);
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
CONSTEXPR_20_TEST(list, of_what_forbids_addresses) {
  hs::list<secret> all{{1}, {3}};
  hs::list<secret> more{{2}};
  all.merge(more);
  more = all;
  more.splice(more.end(), all, all.begin(), all.end());
  CHECK(all.empty());
  CHECK_EQ(more.size(), 6U);
  CHECK_EQ(more.begin()->value * 10 + (--more.end())->value, 13);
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
CONSTEXPR_20_TEST(list, of_what_cant_move) {
  hs::list<fixed> all;
  all.emplace_back(2, 3);
  all.emplace_front(1, 1);
  all.emplace(all.end(), 3, 3);
  all.reverse();
  all.sort([](const fixed &a, const fixed &b) { return a.value < b.value; });
  CHECK_EQ(all.front().value, 1);
  CHECK_EQ(all.back().value, 9);
  hs::list<fixed> other(static_cast<hs::list<fixed> &&>(all));
  all.splice(all.end(), other, other.begin());
  CHECK_EQ(all.size() * 10 + other.size(), 12U);
}

#include "check.hpp"

#include <headstart/type_traits.hpp>
#include <headstart/vector.hpp>

#include <iterator>
#include <sstream>
#include <string>

namespace hs = headstart;

CONSTEXPR_20_TEST(vector, begins_without_memory) {
  const hs::vector<int> none;
  CHECK(none.empty());
  CHECK_EQ(none.size(), 0U);
  CHECK_EQ(none.capacity(), 0U);
  CHECK(none.data() == nullptr);
  CHECK(none.begin() == none.end());
  static_assert(sizeof(none) == 3 * sizeof(void *));
  static_assert(hs::is_nothrow_default_constructible_v<hs::vector<int>>);
  static_assert(hs::is_nothrow_move_constructible_v<hs::vector<int>>);
  static_assert(hs::is_nothrow_move_assignable_v<hs::vector<int>>);
}

CONSTEXPR_20_TEST(vector, of_a_number_of_elements) {
  const hs::vector<int> zeros(3);
  CHECK(zeros == hs::vector<int>{0, 0, 0});
  const hs::vector<int> sevens(4, 7);
  CHECK(sevens == hs::vector<int>{7, 7, 7, 7});
  const hs::vector<int> braces{4, 7};
  CHECK_EQ(braces.size(), 2U);
  CHECK(hs::vector<int>(0).empty());
  CHECK(hs::vector<int>(0, 7).data() == nullptr);
  const hs::vector<hs::vector<int>> deep(2, {1, 2});
  CHECK_EQ(deep[1][1], 2);
}

namespace {
struct stays_here {
  int value = 5;
  constexpr stays_here() noexcept {}
  stays_here(const stays_here &) = delete;
  stays_here &operator=(const stays_here &) = delete;
};
} // namespace
CONSTEXPR_20_TEST(vector, of_elements_that_cannot_move) {
  hs::vector<stays_here> some(3);
  CHECK_EQ(some[2].value, 5);
  const hs::vector<stays_here> all = static_cast<decltype(some) &&>(some);
  CHECK_EQ(all.size(), 3U);
  some.clear();
}

CONSTEXPR_20_TEST(vector, of_a_range) {
  const short numbers[] = {1, 2, 3, 4};
  const hs::vector<int> from_pointers(numbers, numbers + 4);
  CHECK(from_pointers == hs::vector<int>{1, 2, 3, 4});
  const hs::vector<int> backwards(from_pointers.rbegin(), from_pointers.rend());
  CHECK(backwards == hs::vector<int>{4, 3, 2, 1});
  const hs::vector<int> from_range(hs::from_range, numbers);
  CHECK(from_range == from_pointers);
  CHECK(hs::vector<int>(numbers, numbers).empty());
}

CONSTEXPR_20_TEST(vector, copies_and_moves) {
  hs::vector<int> first{1, 2, 3};
  const int *const place = first.data();
  hs::vector<int> copy = first;
  CHECK(copy == first);
  CHECK(copy.data() != place);
  hs::vector<int> moved = static_cast<hs::vector<int> &&>(first);
  CHECK(moved.data() == place);
  CHECK(first.empty()); // NOLINT(bugprone-use-after-move)
  first = copy;
  CHECK(first == copy);
  copy = static_cast<hs::vector<int> &&>(moved);
  CHECK(copy.data() == place);
  copy = {4, 5};
  CHECK(copy == hs::vector<int>{4, 5});
  const auto &itself = copy;
  copy = itself;
  CHECK(copy == hs::vector<int>{4, 5});
}

CONSTEXPR_20_TEST(vector, finds_its_type) {
  const short numbers[] = {1, 2};
  const hs::vector from_list{1, 2, 3};
  static_assert(hs::is_same_v<decltype(from_list), const hs::vector<int>>);
  const hs::vector from_pointers(numbers, numbers + 2);
  static_assert(
      hs::is_same_v<decltype(from_pointers), const hs::vector<short>>);
  const hs::vector with_allocator(numbers, numbers + 2, hs::allocator<short>());
  static_assert(
      hs::is_same_v<decltype(with_allocator), const hs::vector<short>>);
  const hs::vector from_range(hs::from_range, from_list);
  static_assert(hs::is_same_v<decltype(from_range), const hs::vector<int>>);
  const hs::vector of_size(hs::size_t{2}, 'a');
  static_assert(hs::is_same_v<decltype(of_size), const hs::vector<char>>);
  const hs::vector copy(from_list);
  static_assert(hs::is_same_v<decltype(copy), const hs::vector<int>>);
  CHECK(with_allocator == from_pointers);
  CHECK_EQ(from_pointers.size() + of_size.size() + copy.size(), 7U);
}

// It only runs, because a stream does.
TEST(vector, of_what_is_read_once) {
  std::istringstream text("1 2 3 4 5 6 7 8 9 10 11");
  using reader = std::istream_iterator<int>;
  hs::vector<int> all{reader(text), reader()};
  CHECK_EQ(all.size(), 11U);
  CHECK_EQ(all.back(), 11);
  std::istringstream more("70 80 90");
  const auto *const at = all.insert(all.begin() + 1, reader(more), reader());
  CHECK_EQ(*at, 70);
  CHECK(at == all.begin() + 1);
  CHECK_EQ(all[3], 90);
  CHECK_EQ(all[4], 2);
  std::istringstream less("5 6");
  all.assign(reader(less), reader());
  CHECK(all == hs::vector<int>{5, 6});
}

// Elements can forbid to ask for an address, also for that of their vector.
namespace {
struct secret {
  int value;
  template <class T> friend void operator&(T &&) = delete;
};
} // namespace
CONSTEXPR_20_TEST(vector, of_what_forbids_addresses) {
  hs::vector<secret> all{{1}, {2}};
  hs::vector<secret> more;
  more = all;
  more.insert(more.begin(), all[1]);
  all = static_cast<hs::vector<secret> &&>(more);
  CHECK_EQ(all.size(), 3U);
  CHECK_EQ(all[0].value * 10 + all[1].value, 21);
}

// A type can have a vector of itself.
namespace {
struct tree {
  int value = 0;
  hs::vector<tree> branches; // NOLINT(misc-no-recursion)
};
} // namespace
CONSTEXPR_20_TEST(vector, of_the_type_that_it_is_in) {
  tree root;
  root.branches.resize(2);
  root.branches[1].branches.push_back(tree{5, {}});
  const tree copy = root;
  CHECK_EQ(copy.branches[1].branches[0].value, 5);
}

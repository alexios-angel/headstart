#include "../pages.hpp"

#include <headstart/type_traits.hpp>

#include <iterator>
#include <sstream>

namespace hs = headstart;

CONSTEXPR_20_TEST(deque, begins_without_memory) {
  const hs::deque<int> none;
  CHECK(none.empty());
  CHECK_EQ(none.size(), 0U);
  CHECK(none.begin() == none.end());
  static_assert(hs::is_nothrow_default_constructible_v<hs::deque<int>>);
  static_assert(hs::is_nothrow_move_constructible_v<hs::deque<int>>);
  static_assert(hs::is_nothrow_move_assignable_v<hs::deque<int>>);
}

CONSTEXPR_20_TEST(deque, of_a_number_of_elements) {
  const hs::deque<int> zeros(3);
  CHECK(zeros == hs::deque<int>{0, 0, 0});
  const hs::deque<int> sevens(4, 7);
  CHECK(sevens == hs::deque<int>{7, 7, 7, 7});
  const hs::deque<int> braces{4, 7};
  CHECK_EQ(braces.size(), 2U);
  CHECK(hs::deque<int>(0).empty());
  for (const hs::size_t count : {7U, 8U, 9U, 16U, 17U}) {
    const hs::deque<large> many(count, 3);
    CHECK_EQ(many.size(), count);
    CHECK_EQ(many.front().value + many.back().value, 6);
  }
  const hs::deque<hs::deque<int>> deep(2, {1, 2});
  CHECK_EQ(deep[1][1], 2);
}

CONSTEXPR_20_TEST(deque, of_a_range) {
  const short row[] = {1, 2, 3, 4};
  const hs::deque<int> from_pointers(row, row + 4);
  CHECK(from_pointers == hs::deque<int>{1, 2, 3, 4});
  const hs::deque<int> backwards(from_pointers.rbegin(), from_pointers.rend());
  CHECK(backwards == hs::deque<int>{4, 3, 2, 1});
  const hs::deque<int> from_range(hs::from_range, row);
  CHECK(from_range == from_pointers);
  CHECK(hs::deque<int>(row, row).empty());
}

CONSTEXPR_20_TEST(deque, copies_and_moves) {
  for (const int last : {1, 20}) {
    hs::deque<large> first = numbers(1, last);
    const large *const place = &first.front();
    hs::deque<large> copy = first;
    CHECK(copy == first);
    copy.front() = 9;
    CHECK_EQ(first.front().value, 1);
    hs::deque<large> moved = static_cast<hs::deque<large> &&>(first);
    CHECK(&moved.front() == place);
    CHECK(first.empty()); // NOLINT(bugprone-use-after-move)
    first = copy;
    CHECK(first == copy);
    copy = static_cast<hs::deque<large> &&>(moved);
    CHECK(&copy.front() == place);
    copy = {4, 5};
    CHECK(copy == hs::deque<large>{4, 5});
    const auto &itself = copy;
    copy = itself;
    CHECK(copy == hs::deque<large>{4, 5});
    copy = first;
    CHECK(copy == first);
  }
}

CONSTEXPR_20_TEST(deque, finds_its_type) {
  const short row[] = {1, 2};
  const hs::deque from_list{1, 2, 3};
  static_assert(hs::is_same_v<decltype(from_list), const hs::deque<int>>);
  const hs::deque from_pointers(row, row + 2);
  static_assert(hs::is_same_v<decltype(from_pointers), const hs::deque<short>>);
  const hs::deque with_allocator(row, row + 2, hs::allocator<short>());
  static_assert(
      hs::is_same_v<decltype(with_allocator), const hs::deque<short>>);
  const hs::deque from_range(hs::from_range, from_list);
  static_assert(hs::is_same_v<decltype(from_range), const hs::deque<int>>);
  const hs::deque of_size(hs::size_t{2}, 'a');
  static_assert(hs::is_same_v<decltype(of_size), const hs::deque<char>>);
  const hs::deque copy(from_list);
  static_assert(hs::is_same_v<decltype(copy), const hs::deque<int>>);
  CHECK(with_allocator == from_pointers);
  CHECK_EQ(from_pointers.size() + of_size.size() + copy.size(), 7U);
}

// It only runs, because a stream does.
TEST(deque, of_what_is_read_once) {
  std::istringstream text("1 2 3 4 5 6 7 8 9 10 11");
  using reader = std::istream_iterator<int>;
  hs::deque<int> all{reader(text), reader()};
  CHECK_EQ(all.size(), 11U);
  CHECK_EQ(all.back(), 11);
  std::istringstream more("70 80 90");
  const auto at = all.insert(all.begin() + 1, reader(more), reader());
  CHECK_EQ(*at, 70);
  CHECK(at == all.begin() + 1);
  CHECK_EQ(all[3], 90);
  CHECK_EQ(all[4], 2);
  std::istringstream less("5 6");
  all.assign(reader(less), reader());
  CHECK(all == hs::deque<int>{5, 6});
  std::istringstream longer("7 8 9");
  all.assign(reader(longer), reader());
  CHECK(all == hs::deque<int>{7, 8, 9});
}

namespace {
// It forbids to ask for its address, also for that of its deque.
struct secret {
  int value;
  template <class T> friend void operator&(T &&) = delete;
};
// It stays where it is made.
struct fixed {
  int value = 5;
  fixed() = default;
  constexpr explicit fixed(int number) : value(number) {}
  fixed(const fixed &) = delete;
  fixed &operator=(const fixed &) = delete;
};
// It has a deque of its own kind.
struct tree {
  int value = 0;
  hs::deque<tree> branches; // NOLINT(misc-no-recursion)
};
} // namespace

CONSTEXPR_20_TEST(deque, of_what_forbids_addresses) {
  hs::deque<secret> all{{1}, {2}};
  hs::deque<secret> more;
  more = all;
  more.insert(more.begin() + 1, all[1]);
  all = static_cast<hs::deque<secret> &&>(more);
  CHECK_EQ(all.size(), 3U);
  CHECK_EQ(all[0].value * 10 + all[1].value, 12);
}
CONSTEXPR_20_TEST(deque, of_what_cant_move) {
  hs::deque<fixed> all(300);
  all.emplace_back(6);
  all.emplace_front(4);
  CHECK_EQ(all.front().value * 100 + all[1].value * 10 + all.back().value, 456);
  all.resize(2);
  CHECK_EQ(all.front().value * 10 + all.back().value, 45);
  all.pop_back();
  all.pop_front();
  CHECK(all.empty());
  // A range only has to give what one can be made of.
  const int numbers[] = {1, 2, 3};
  const hs::deque<fixed> made(numbers, numbers + 3);
  CHECK_EQ(made.back().value, 3);
}
CONSTEXPR_20_TEST(deque, of_the_type_that_it_is_in) {
  tree root;
  root.branches.resize(2);
  root.branches[1].branches.push_front(tree{5, {}});
  const tree copy = root;
  CHECK_EQ(copy.branches[1].branches[0].value, 5);
}

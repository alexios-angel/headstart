// An iterator that counts what is left.
// needs: c++20
#include "../../algorithms/kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/iterator.hpp>
#include <headstart/memory.hpp>
#include <headstart/span.hpp>
#include <headstart/utility.hpp>

#include <compare>
#include <iterator>
#include <list>
#include <type_traits>

namespace hs = headstart;

namespace {
/// Reads each number once, and can't be copied.
struct only_moves {
  using value_type = int;
  using difference_type = int;
  int number = 0;
  constexpr only_moves() = default;
  constexpr explicit only_moves(int first) : number(first) {}
  constexpr only_moves(only_moves &&) = default;
  constexpr only_moves &operator=(only_moves &&) = default;
  constexpr int operator*() const { return number; }
  constexpr only_moves &operator++() {
    ++number;
    return *this;
  }
  constexpr int operator++(int) { return number++; }
};
struct point {
  int x;
};
} // namespace

CONSTEXPR_TEST(iterator, counts_down_to_its_end) {
  const int numbers[] = {1, 2, 3, 4};
  hs::counted_iterator<const int *> it(numbers, 3);
  int sum = 0;
  for (; it != hs::default_sentinel; ++it) {
    sum = sum * 10 + *it;
  }
  CHECK_EQ(sum, 123);
  CHECK_EQ(it.count(), 0);
  CHECK(it.base() == numbers + 3);
  CHECK_EQ(it - hs::default_sentinel, 0);
  it -= 2;
  CHECK_EQ(hs::default_sentinel - it, 2);
  CHECK_EQ(it - hs::default_sentinel, -2);
  static_assert(noexcept(it == hs::default_sentinel));
  static_assert(noexcept(it - hs::default_sentinel));
  static_assert(noexcept(hs::default_sentinel - it));
}

CONSTEXPR_TEST(iterator, counts_while_it_steps_and_jumps) {
  const int numbers[] = {1, 2, 3, 4};
  hs::counted_iterator<const int *> it(numbers, 4);
  CHECK_EQ(*it++, 1);
  CHECK_EQ(it.count(), 3);
  CHECK_EQ(*++it, 3);
  CHECK_EQ(*it--, 3);
  CHECK_EQ(*--it, 1);
  CHECK_EQ(it.count(), 4);
  it += 3;
  CHECK_EQ(*it, 4);
  CHECK_EQ(it.count(), 1);
  it -= 1;
  CHECK_EQ((it + 1).count(), 1);
  CHECK_EQ((1 + it).count(), 1);
  CHECK_EQ((it - 2).count(), 4);
  CHECK_EQ(*(it - 2), 1);
  CHECK_EQ(it[1], 4);
}

CONSTEXPR_TEST(iterator, counters_compare_how_far_they_are) {
  int numbers[] = {1, 2, 3};
  const hs::counted_iterator<int *> first(numbers, 3);
  const hs::counted_iterator<const int *> second(numbers + 1, 2);
  CHECK_EQ(second - first, 1);
  CHECK_EQ(first - second, -1);
  CHECK(first != second && !(first == second));
  CHECK(first < second && first <= second);
  CHECK(second > first && second >= first);
  CHECK((first <=> second) < 0);
  CHECK((second <=> second) == std::strong_ordering::equal);
  hs::counted_iterator<const int *> other = first;
  CHECK(other == first && other.base() == numbers);
  other = hs::counted_iterator<int *>(numbers + 2, 1);
  CHECK_EQ(*other, 3);
  CHECK_EQ(other.count(), 1);
}

CONSTEXPR_TEST(iterator, counts_for_iterators_that_only_move) {
  hs::counted_iterator<only_moves> it(only_moves(5), 2);
  CHECK_EQ(*it, 5);
  CHECK_EQ(it++, 5);
  CHECK_EQ(it.count(), 1);
  hs::counted_iterator<only_moves> other = static_cast<decltype(it) &&>(it);
  CHECK_EQ(*other, 6);
  ++other;
  CHECK(other == hs::default_sentinel);
  CHECK_EQ(*static_cast<decltype(it) &&>(other).base(), 7);
  const hs::counted_iterator<only_moves> empty;
  CHECK_EQ(empty.count(), 0);
}

CONSTEXPR_TEST(iterator, counters_pass_on_what_they_have_inside) {
  point points[] = {{1}, {2}};
  hs::counted_iterator<point *> it(points, 2);
  CHECK_EQ(it->x, 1);
  static_assert(std::is_same_v<decltype(hs::ranges::iter_move(it)), point &&>);
  hs::ranges::iter_swap(it, hs::counted_iterator<point *>(points + 1, 1));
  CHECK_EQ(it->x, 2);
  CHECK(hs::to_address(it) == points);
}

// A pointer says that in iterator_traits only.
CONSTEXPR_TEST(iterator, counts_elements_that_are_side_by_side) {
  int numbers[] = {1, 2, 3, 4};
  const hs::counted_iterator<int *> it(numbers, 4);
  static_assert(hs::detail::level_of<hs::counted_iterator<int *>> ==
                hs::detail::level::contiguous);
  const hs::span<int> row(it, 3);
  CHECK_EQ(row[2], 3);
  int target[3] = {};
  CHECK(hs::copy(it, it + 3, target) == target + 3);
  CHECK(kinds::holds(target, {1, 2, 3}));
  const hs::counted_iterator<int *> to(target, 3);
  CHECK(hs::copy(numbers + 1, numbers + 4, to) == hs::default_sentinel);
  CHECK(kinds::holds(target, {2, 3, 4}));
  CHECK_EQ(hs::find(it, it + 4, 3).count(), 2);
}

#if HEADSTART_EXCEPTIONS
namespace {
/// Can't go on from its first number.
struct gets_stuck {
  using value_type = int;
  using difference_type = int;
  int operator*() const { return 1; }
  gets_stuck &operator++() { throw 1; }
  int operator++(int) { throw 1; }
};
} // namespace
// At run time only, as nothing can be thrown in a constant.
TEST(iterator, counts_only_the_steps_that_it_has_taken) {
  hs::counted_iterator<gets_stuck> it(gets_stuck(), 3);
  bool is_stuck = false;
  try {
    it++;
  } catch (int) {
    is_stuck = true;
  }
  CHECK(is_stuck);
  CHECK_EQ(it.count(), 3);
}
#endif

// At run time only, as std::list isn't constexpr before C++26.
TEST(iterator, counts_for_iterators_of_std) {
  std::list<int> list = {1, 2, 3};
  hs::counted_iterator<std::list<int>::iterator> it(list.begin(), 2);
  CHECK_EQ(*it++, 1);
  CHECK_EQ(*it++, 2);
  CHECK(it == hs::default_sentinel);
  CHECK_EQ(*--it, 2);
}

static_assert(hs::contiguous_iterator<hs::counted_iterator<int *>>);
static_assert(hs::sized_sentinel_for<hs::default_sentinel_t,
                                     hs::counted_iterator<int *>>);
static_assert(!std::is_convertible_v<hs::counted_iterator<const int *>,
                                     hs::counted_iterator<int *>>);
static_assert(
    std::is_same_v<hs::iterator_traits<hs::counted_iterator<int *>>::pointer,
                   int *>);
static_assert(
    std::is_same_v<hs::counted_iterator<only_moves>::value_type, int>);

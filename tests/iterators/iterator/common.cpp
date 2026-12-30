// One type for an iterator and the end that belongs to it.
// needs: c++20
#include "../../algorithms/kinds.hpp"

#include <headstart/iterator.hpp>

#include <iterator>
#include <numeric>
#include <string>
#include <type_traits>

namespace hs = headstart;

namespace {
struct at_zero {
  friend constexpr bool operator==(const int *it, at_zero) { return *it == 0; }
};
struct point {
  int x;
};
/// Gives points that it makes, each of them once.
struct makes_points {
  using value_type = point;
  using difference_type = int;
  int next = 0;
  constexpr point operator*() const { return point{next}; }
  constexpr makes_points &operator++() {
    ++next;
    return *this;
  }
  constexpr void operator++(int) { ++next; }
  friend constexpr bool operator==(const makes_points &it, int last) {
    return it.next == last;
  }
};
using counted = hs::counted_iterator<const int *>;
using common = hs::common_iterator<counted, hs::default_sentinel_t>;
using to_zero = hs::common_iterator<const int *, at_zero>;
} // namespace

CONSTEXPR_TEST(iterator, common_goes_on_until_the_end) {
  const int numbers[] = {1, 2, 3, 0};
  to_zero it = numbers;
  const to_zero last = at_zero();
  int sum = 0;
  for (; it != last; ++it) {
    sum = sum * 10 + *it;
  }
  CHECK_EQ(sum, 123);
  CHECK(it == last && last == it && last == last);
  CHECK(it == to_zero(numbers + 3));
  CHECK(it != to_zero(numbers));
}

CONSTEXPR_TEST(iterator, common_knows_a_distance_if_its_parts_do) {
  const int numbers[] = {1, 2, 3};
  const common first = counted(numbers, 3);
  const common last = hs::default_sentinel;
  CHECK_EQ(last - first, 3);
  CHECK_EQ(first - last, -3);
  CHECK_EQ(last - last, 0);
  CHECK_EQ(hs::next(first, 2) - first, 2);
}

CONSTEXPR_TEST(iterator, common_steps_and_gives_what_was_there) {
  const int numbers[] = {4, 5};
  to_zero it = numbers;
  CHECK_EQ(*it++, 4);
  CHECK_EQ(*it, 5);
  using makes = hs::common_iterator<makes_points, int>;
  makes made = makes_points{3};
  CHECK_EQ(made->x, 3);
  CHECK_EQ((*made++).x, 3);
  CHECK_EQ((*made).x, 4);
  CHECK(made != makes(6));
  CHECK(++made == makes(5));
}

CONSTEXPR_TEST(iterator, common_points_to_members_and_swaps) {
  point points[] = {{1}, {2}};
  using it = hs::common_iterator<point *, hs::unreachable_sentinel_t>;
  const it first = points;
  CHECK_EQ(first->x, 1);
  static_assert(
      std::is_same_v<decltype(hs::ranges::iter_move(first)), point &&>);
  hs::ranges::iter_swap(first, it(points + 1));
  CHECK_EQ(first->x, 2);
}

CONSTEXPR_TEST(iterator, common_converts_and_changes_its_side) {
  int numbers[] = {1, 0};
  using changes = hs::common_iterator<int *, hs::unreachable_sentinel_t>;
  using reads = hs::common_iterator<const int *, hs::unreachable_sentinel_t>;
  reads it = changes(numbers);
  CHECK_EQ(*it, 1);
  it = changes(hs::unreachable_sentinel);
  CHECK(it == reads(hs::unreachable_sentinel));
  CHECK(it != reads(numbers));
  it = changes(numbers + 1);
  CHECK_EQ(*it, 0);
}

// At run time only, as std::accumulate isn't constexpr before C++20's library.
TEST(iterator, common_works_in_algorithms_of_std) {
  const int numbers[] = {1, 2, 3, 0, 9};
  CHECK_EQ(std::accumulate(to_zero(numbers), to_zero(at_zero()), 0), 6);
}

static_assert(hs::forward_iterator<to_zero>);
static_assert(!hs::bidirectional_iterator<to_zero>);
static_assert(hs::input_iterator<hs::common_iterator<makes_points, int>>);
static_assert(!hs::forward_iterator<hs::common_iterator<makes_points, int>>);
static_assert(std::is_same_v<hs::iterator_traits<to_zero>::iterator_category,
                             hs::forward_iterator_tag>);
static_assert(
    std::is_same_v<hs::iterator_traits<to_zero>::pointer, const int *>);
/// Can go through its numbers twice, but they are only values. So it is a
/// forward iterator of C++20, and an input iterator of C++17.
struct gives_values {
  using iterator_category = std::input_iterator_tag;
  using iterator_concept = std::forward_iterator_tag;
  using value_type = int;
  using difference_type = int;
  int operator*() const;
  gives_values &operator++();
  gives_values operator++(int);
  bool operator==(const gives_values &) const;
};
using common_values =
    hs::common_iterator<gives_values, hs::unreachable_sentinel_t>;
static_assert(hs::forward_iterator<common_values>);
static_assert(hs::detail::level_of<common_values> ==
              hs::detail::level::forward);
static_assert(
    std::is_same_v<hs::iterator_traits<common_values>::iterator_category,
                   hs::input_iterator_tag>);
static_assert(std::is_same_v<hs::iter_difference_t<common>, hs::ptrdiff_t>);
static_assert(
    !std::is_default_constructible_v<hs::common_iterator<
        hs::back_insert_iterator<std::string>, hs::unreachable_sentinel_t>>);

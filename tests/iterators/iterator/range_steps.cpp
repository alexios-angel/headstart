// Steps that may end at a sentinel.
// needs: c++20
#include "../../algorithms/kinds.hpp"

#include <headstart/iterator.hpp>

#include <forward_list>
#include <initializer_list>
#include <iterator>
#include <type_traits>

namespace hs = headstart;

namespace {
constexpr int numbers[] = {1, 2, 3, 4, 5};
/// The end of an array, without a word about how far it is.
struct five {
  friend constexpr bool operator==(const int *it, five) { return *it == 5; }
};
using walks = kinds::walker<const int, std::bidirectional_iterator_tag>;
using runs = kinds::walker<const int, std::forward_iterator_tag>;
struct walks_to_five {
  template <class Tag>
  friend constexpr bool operator==(const kinds::walker<const int, Tag> &it,
                                   walks_to_five) {
    return *it == 5;
  }
};
} // namespace

CONSTEXPR_TEST(iterator, ranges_advance_goes_some_steps) {
  const int *p = numbers;
  hs::ranges::advance(p, 3);
  CHECK_EQ(*p, 4);
  hs::ranges::advance(p, -2);
  CHECK_EQ(*p, 2);
  walks w{numbers};
  hs::ranges::advance(w, 3);
  CHECK_EQ(*w, 4);
  hs::ranges::advance(w, -2);
  CHECK_EQ(*w, 2);
  runs r{numbers};
  hs::ranges::advance(r, 4);
  CHECK_EQ(*r, 5);
}

CONSTEXPR_TEST(iterator, ranges_advance_goes_to_an_end) {
  const int *p = numbers;
  hs::ranges::advance(p, five());
  CHECK(p == numbers + 4);
  hs::ranges::advance(p, numbers + 2);
  CHECK(p == numbers + 2);
  hs::counted_iterator<const int *> c(numbers, 3);
  hs::ranges::advance(c, hs::default_sentinel);
  CHECK(c.base() == numbers + 3);
  walks w{numbers};
  hs::ranges::advance(w, walks_to_five());
  CHECK(w.place == numbers + 4);
}

CONSTEXPR_TEST(iterator, ranges_advance_stops_at_an_end) {
  const int *p = numbers;
  CHECK_EQ(hs::ranges::advance(p, 2, numbers + 5), 0);
  CHECK(p == numbers + 2);
  CHECK_EQ(hs::ranges::advance(p, 7, numbers + 5), 4);
  CHECK(p == numbers + 5);
  CHECK_EQ(hs::ranges::advance(p, -2, numbers), 0);
  CHECK(p == numbers + 3);
  CHECK_EQ(hs::ranges::advance(p, -4, numbers), -1);
  CHECK(p == numbers);
  CHECK_EQ(hs::ranges::advance(p, 0, numbers + 5), 0);
  CHECK(p == numbers);
  p = numbers + 5;
  CHECK_EQ(hs::ranges::advance(p, 0, numbers), 0);
  CHECK(p == numbers + 5);
  p = numbers;
  CHECK_EQ(hs::ranges::advance(p, 9, five()), 5);
  CHECK(p == numbers + 4);
}

CONSTEXPR_TEST(iterator, ranges_advance_walks_to_an_end) {
  walks w{numbers};
  CHECK_EQ(hs::ranges::advance(w, 2, walks_to_five()), 0);
  CHECK_EQ(*w, 3);
  CHECK_EQ(hs::ranges::advance(w, 5, walks_to_five()), 3);
  CHECK_EQ(*w, 5);
  CHECK_EQ(hs::ranges::advance(w, -9, walks{numbers + 1}), -6);
  CHECK_EQ(*w, 2);
  CHECK_EQ(hs::ranges::advance(w, -1, walks{numbers}), 0);
  CHECK_EQ(*w, 1);
}

CONSTEXPR_TEST(iterator, ranges_next_and_prev_leave_their_argument) {
  CHECK_EQ(*hs::ranges::next(numbers), 2);
  CHECK_EQ(*hs::ranges::next(numbers, 3), 4);
  CHECK_EQ(*hs::ranges::next(numbers, five()), 5);
  CHECK(hs::ranges::next(numbers, 9, numbers + 5) == numbers + 5);
  CHECK_EQ(*hs::ranges::next(walks{numbers}, 2, walks_to_five()), 3);
  CHECK_EQ(*hs::ranges::prev(numbers + 5), 5);
  CHECK_EQ(*hs::ranges::prev(numbers + 5, 2), 4);
  CHECK_EQ(*hs::ranges::prev(walks{numbers + 4}, 9, walks{numbers + 1}), 2);
}

CONSTEXPR_TEST(iterator, ranges_distance_counts_or_subtracts) {
  CHECK_EQ(hs::ranges::distance(numbers, numbers + 5), 5);
  CHECK_EQ(hs::ranges::distance(numbers + 5, numbers), -5);
  CHECK_EQ(hs::ranges::distance(+numbers, five()), 4);
  CHECK_EQ(hs::ranges::distance(walks{numbers}, walks_to_five()), 4);
  CHECK_EQ(hs::ranges::distance(walks{numbers}, walks{numbers + 3}), 3);
  const hs::counted_iterator<const int *> c(numbers, 3);
  CHECK_EQ(hs::ranges::distance(c, hs::default_sentinel), 3);
}

template <class F, class... T>
inline constexpr bool takes = std::is_invocable_v<F, T...>;
static_assert(takes<decltype(hs::ranges::prev), walks>);
static_assert(!takes<decltype(hs::ranges::prev), runs>);
static_assert(!takes<decltype(hs::ranges::next), int, char *>);
static_assert(!takes<decltype(hs::ranges::distance), int *, char *>);
// They are objects, so that nothing is looked for where a type comes from.
static_assert(std::is_object_v<decltype(hs::ranges::next)>);

CONSTEXPR_TEST(iterator, ranges_distance_goes_through_a_range) {
  CHECK_EQ(hs::ranges::distance(numbers), 5);
  const std::initializer_list<int> list = {1, 2};
  CHECK_EQ(hs::ranges::distance(list), 2);
}

// At run time only, as std::forward_list isn't constexpr before C++26.
TEST(iterator, ranges_distance_counts_what_has_no_size) {
  const std::forward_list<int> list = {1, 2, 3};
  CHECK_EQ(hs::ranges::distance(list), 3);
}

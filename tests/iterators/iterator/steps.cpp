// advance, distance, next and prev, for iterators that jump or walk.
#include "check.hpp"

#include <headstart/iterator.hpp>

#include <list>

namespace hs = headstart;

namespace {
/// Goes through an array one by one, and counts its steps.
struct walker {
  using iterator_category = hs::bidirectional_iterator_tag;
  using value_type = int;
  using difference_type = hs::ptrdiff_t;
  using pointer = const int *;
  using reference = const int &;
  const int *place;
  int steps = 0;
  constexpr reference operator*() const { return *place; }
  constexpr walker &operator++() {
    ++place;
    ++steps;
    return *this;
  }
  constexpr walker &operator--() {
    --place;
    ++steps;
    return *this;
  }
  friend constexpr bool operator!=(const walker &a, const walker &b) {
    return a.place != b.place;
  }
};
constexpr int numbers[] = {1, 2, 3, 4, 5};
} // namespace

CONSTEXPR_TEST(iterator, pointers_jump) {
  const int *p = numbers;
  hs::advance(p, 3);
  CHECK_EQ(*p, 4);
  hs::advance(p, -1);
  CHECK_EQ(*p, 3);
  CHECK_EQ(hs::distance(numbers, numbers + 5), 5);
  CHECK_EQ(hs::distance(numbers + 5, numbers), -5);
  CHECK_EQ(*hs::next(numbers), 2);
  CHECK_EQ(*hs::prev(numbers + 5, 2), 4);
}

CONSTEXPR_TEST(iterator, others_walk) {
  walker w{numbers};
  hs::advance(w, 3);
  CHECK_EQ(*w, 4);
  CHECK_EQ(w.steps, 3);
  hs::advance(w, -2);
  CHECK_EQ(*w, 2);
  CHECK_EQ(w.steps, 5);
  CHECK_EQ(hs::distance(walker{numbers}, walker{numbers + 5}), 5);
  CHECK_EQ(*hs::next(walker{numbers}, 4), 5);
  CHECK_EQ(*hs::prev(walker{numbers + 4}), 4);
}

// At run time only, as std::list isn't constexpr before C++26.
TEST(iterator, iterators_of_std_work) {
  std::list<int> list = {1, 2, 3};
  CHECK_EQ(hs::distance(list.begin(), list.end()), 3);
  CHECK_EQ(*hs::prev(list.end()), 3);
}

CONSTEXPR_TEST(iterator, a_list_of_values_has_two_ends) {
  const std::initializer_list<int> list = {1, 2, 3};
  CHECK_EQ(*hs::cbegin(list), 1);
  CHECK(hs::cend(list) == list.end());
  CHECK_EQ(*hs::rbegin(list), 3);
  CHECK_EQ(*hs::data(list), 1);
}

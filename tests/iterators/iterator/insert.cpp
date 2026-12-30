// Iterators that put what is written to them into a container.
#include "check.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/iterator.hpp>

#include <initializer_list>
#include <iterator>
#include <list>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace hs = headstart;

namespace {
/// The least that a container needs for these iterators.
struct row {
  using value_type = int;
  int values[8] = {};
  int count = 0;

  constexpr const int *begin() const { return values; }
  constexpr const int *insert(const int *place, int value) {
    int *const hole = values + (place - values);
    hs::copy_backward(hole, values + count, values + count + 1);
    *hole = value;
    ++count;
    return hole;
  }
  constexpr void push_back(int value) { insert(values + count, value); }
  constexpr void push_front(int value) { insert(values, value); }
  constexpr bool holds(std::initializer_list<int> wanted) const {
    return hs::equal(values, values + count, wanted.begin(), wanted.end());
  }
};
constexpr int numbers[] = {1, 2, 3};

/// The standard names the members, for classes that are derived from these.
struct knows_its_place : hs::insert_iterator<row> {
  using hs::insert_iterator<row>::insert_iterator;
  constexpr hs::ptrdiff_t place() const { return iter - container->begin(); }
};

template <class Ours, class Theirs>
inline constexpr bool has_types_of =
    std::is_same_v<typename Ours::iterator_category,
                   typename Theirs::iterator_category> &&
    std::is_same_v<typename Ours::container_type,
                   typename Theirs::container_type> &&
    std::is_same_v<typename Ours::value_type, typename Theirs::value_type> &&
    std::is_same_v<typename Ours::pointer, typename Theirs::pointer> &&
    std::is_same_v<typename Ours::reference, typename Theirs::reference> &&
    std::is_same_v<typename Ours::difference_type,
                   typename Theirs::difference_type>;
} // namespace

CONSTEXPR_TEST(iterator, inserters_put_each_value_into_a_container) {
  row r;
  hs::copy(numbers, numbers + 3, hs::back_inserter(r));
  CHECK(r.holds({1, 2, 3}));
  hs::copy(numbers, numbers + 2, hs::front_inserter(r));
  CHECK(r.holds({2, 1, 1, 2, 3}));
  *hs::copy(numbers, numbers + 2, hs::inserter(r, r.begin() + 1)) = 9;
  CHECK(r.holds({2, 1, 2, 9, 1, 1, 2, 3}));
}

CONSTEXPR_TEST(iterator, inserters_do_nothing_but_for_an_assignment) {
  row r;
  auto back = hs::back_inserter(r);
  auto front = hs::front_inserter(r);
  auto middle = hs::inserter(r, r.begin());
  CHECK(&*back == &back && &++back == &back);
  CHECK(&*front == &front && &++front == &front);
  CHECK(&*middle == &middle && &++middle == &middle && &middle++ == &middle);
  back++;
  front++;
  CHECK_EQ(r.count, 0);
  *back++ = 5;
  *front++ = 4;
  CHECK(r.holds({4, 5}));
}

CONSTEXPR_TEST(iterator, inserters_have_the_names_of_the_standard) {
  row r;
  knows_its_place it(r, r.begin());
  CHECK_EQ(it.place(), 0);
  *it = 1;
  CHECK_EQ(it.place(), 1);
}

// At run time only, as the containers of std aren't constexpr in C++17.
TEST(iterator, inserters_move_values_into_containers_of_std) {
  std::vector<std::unique_ptr<int>> v;
  *hs::back_inserter(v) = std::make_unique<int>(2);
  *hs::inserter(v, v.begin()) = std::make_unique<int>(1);
  std::list<std::unique_ptr<int>> l;
  *hs::front_inserter(l) = std::move(v[1]);
  CHECK_EQ(*v[0], 1);
  CHECK(v[1] == nullptr);
  CHECK_EQ(*l.front(), 2);
}

TEST(iterator, inserters_work_in_algorithms_of_std) {
  std::vector<int> v;
  std::copy(numbers, numbers + 3, hs::back_inserter(v));
  const std::vector<int> more = {8, 9};
  std::copy(more.begin(), more.end(), hs::inserter(v, v.begin() + 1));
  CHECK((v == std::vector<int>{1, 8, 9, 2, 3}));
}

static_assert(has_types_of<hs::back_insert_iterator<std::vector<int>>,
                           std::back_insert_iterator<std::vector<int>>>);
static_assert(has_types_of<hs::front_insert_iterator<std::list<int>>,
                           std::front_insert_iterator<std::list<int>>>);
static_assert(has_types_of<hs::insert_iterator<std::vector<int>>,
                           std::insert_iterator<std::vector<int>>>);
static_assert(!std::is_convertible_v<
              std::vector<int> &, hs::back_insert_iterator<std::vector<int>>>);

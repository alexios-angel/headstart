// An iterator that gives its elements away.
#include "../../algorithms/kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/iterator.hpp>
#include <headstart/utility.hpp>

#include <algorithm>
#include <iterator>
#include <memory>
#include <type_traits>
#include <vector>

namespace hs = headstart;

namespace {
struct point {
  int x;
};
/// Gives numbers that aren't in memory.
struct squares {
  using iterator_category = hs::input_iterator_tag;
  using value_type = int;
  using difference_type = hs::ptrdiff_t;
  using pointer = void;
  using reference = int;
  int root;
  constexpr int operator*() const { return root * root; }
  constexpr squares &operator++() {
    ++root;
    return *this;
  }
  constexpr squares operator++(int) {
    const squares old = *this;
    ++root;
    return old;
  }
  friend constexpr bool operator==(squares a, squares b) {
    return a.root == b.root;
  }
  friend constexpr bool operator!=(squares a, squares b) {
    return a.root != b.root;
  }
};
/// Has only the two comparisons that the others are made of.
struct two_signs {
  using iterator_category = hs::input_iterator_tag;
  using value_type = int;
  using difference_type = hs::ptrdiff_t;
  using pointer = const int *;
  using reference = const int &;
  const int *at;
  constexpr const int &operator*() const { return *at; }
  friend constexpr bool operator==(two_signs a, two_signs b) {
    return a.at == b.at;
  }
  friend constexpr bool operator<(two_signs a, two_signs b) {
    return a.at < b.at;
  }
};
template <class It>
using given = typename hs::iterator_traits<hs::move_iterator<It>>::reference;
} // namespace

CONSTEXPR_TEST(iterator, gives_its_elements_away) {
  kinds::careful source[] = {1, 2, 3};
  kinds::careful target[3];
  hs::copy(hs::make_move_iterator(source), hs::make_move_iterator(source + 3),
           target);
  CHECK(kinds::holds(target, {1, 2, 3}));
  CHECK(source[0].is_moved && source[1].is_moved && source[2].is_moved);
  const kinds::careful moved = hs::make_move_iterator(target)[1];
  CHECK_EQ(moved.value, 2);
  CHECK(target[1].is_moved && !target[0].is_moved);
}

CONSTEXPR_TEST(iterator, moves_and_steps_like_the_one_inside) {
  int numbers[] = {1, 2, 3, 4, 5};
  auto it = hs::make_move_iterator(numbers);
  CHECK_EQ(*++it, 2);
  CHECK_EQ(*it++, 2);
  CHECK_EQ(*it--, 3);
  CHECK_EQ(*--it, 1);
  it += 3;
  CHECK_EQ(*it, 4);
  it -= 2;
  CHECK_EQ(*it, 2);
  CHECK_EQ(*(it + 1), 3);
  CHECK_EQ(*(2 + it), 4);
  CHECK_EQ(*(it - 1), 1);
  CHECK_EQ(it[3], 5);
  CHECK(it.base() == numbers + 1);
}

CONSTEXPR_TEST(iterator, movers_compare_what_is_inside) {
  int numbers[] = {1, 2, 3};
  const hs::move_iterator<int *> first(numbers);
  const hs::move_iterator<const int *> last(numbers + 3);
  CHECK_EQ(last - first, 3);
  CHECK(first != last);
  CHECK(!(first == last));
  CHECK(first < last && first <= last);
  CHECK(!(first > last) && !(first >= last));
  CHECK(last > first && last >= first && first <= first && first >= first);
  hs::move_iterator<const int *> other = first;
  CHECK(other == first);
  other = first + 1;
  CHECK_EQ(*other, 2);
}

CONSTEXPR_TEST(iterator, movers_need_two_comparisons_for_all_six) {
  const int numbers[] = {1, 2};
  const auto first = hs::make_move_iterator(two_signs{numbers});
  const auto last = hs::make_move_iterator(two_signs{numbers + 2});
  CHECK(first == first && !(first == last));
  CHECK(first != last && !(first != first));
  CHECK(first < last && !(last < first) && !(first < first));
  CHECK(last > first && !(first > last) && !(first > first));
  CHECK(first <= last && !(last <= first) && first <= first);
  CHECK(last >= first && !(first >= last) && first >= first);
}

CONSTEXPR_TEST(iterator, movers_give_values_where_there_are_no_objects) {
  auto it = hs::make_move_iterator(squares{3});
  CHECK_EQ(*it, 9);
  ++it;
  CHECK_EQ(*it, 16);
  it++;
  CHECK(it.base() == squares{5} && it.base() != squares{4});
  CHECK(it == hs::make_move_iterator(squares{5}));
  CHECK(it != hs::make_move_iterator(squares{4}));
  point points[] = {{4}};
  CHECK_EQ(hs::make_move_iterator(points).operator->()->x, 4);
}

// At run time only, as the containers and algorithms of std aren't constexpr in
// C++17.
TEST(iterator, movers_work_with_std) {
  std::vector<std::unique_ptr<int>> source;
  source.push_back(std::make_unique<int>(2));
  source.push_back(std::make_unique<int>(1));
  std::vector<std::unique_ptr<int>> target(
      hs::make_move_iterator(source.begin()),
      hs::make_move_iterator(source.end()));
  CHECK(source[0] == nullptr && source[1] == nullptr);
  CHECK_EQ(*target[0], 2);
  std::copy(hs::make_move_iterator(target.rbegin()),
            hs::make_move_iterator(target.rend()), source.begin());
  CHECK_EQ(*source[0], 1);
  CHECK_EQ(*source[1], 2);
}

static_assert(std::is_same_v<given<int *>, int &&>);
static_assert(std::is_same_v<given<const int *>, const int &&>);
static_assert(std::is_same_v<given<squares>, int>);
static_assert(std::is_same_v<given<std::vector<bool>::iterator>,
                             std::vector<bool>::reference>);
// The tag of a user stays if it doesn't promise random access.
namespace {
struct own_tag : hs::bidirectional_iterator_tag {};
struct own_jumping_tag : hs::random_access_iterator_tag {};
template <class Tag, class Outer>
constexpr bool becomes =
    std::is_same_v<
        typename hs::move_iterator<kinds::walker<int, Tag>>::iterator_category,
        Outer> &&
    std::is_same_v<typename hs::reverse_iterator<
                       kinds::walker<int, Tag>>::iterator_category,
                   Outer>;
} // namespace
static_assert(becomes<own_tag, own_tag>);
static_assert(becomes<own_jumping_tag, std::random_access_iterator_tag>);
static_assert(
    becomes<hs::contiguous_iterator_tag, std::random_access_iterator_tag>);
static_assert(
    becomes<hs::bidirectional_iterator_tag, std::bidirectional_iterator_tag>);
static_assert(std::is_same_v<hs::move_iterator<int *>::pointer, int *>);
static_assert(!std::is_convertible_v<int *, hs::move_iterator<int *>>);
static_assert(!std::is_convertible_v<hs::move_iterator<const int *>,
                                     hs::move_iterator<int *>>);
static_assert(!std::is_assignable_v<hs::move_iterator<int *> &,
                                    hs::move_iterator<const int *>>);
static_assert(sizeof(hs::move_iterator<int *>) == sizeof(int *));
static_assert(hs::detail::level_of<hs::move_iterator<int *>> ==
              hs::detail::level::random_access);

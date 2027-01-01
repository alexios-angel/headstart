// The way back, and begin(), size() and the like.
#include "check.hpp"

#include <headstart/iterator.hpp>
#include <headstart/type_traits.hpp>

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <type_traits>
#include <vector>

namespace hs = headstart;

namespace {
constexpr int numbers[] = {1, 2, 3, 4, 5};
struct point {
  int x;
};
/// A container with the least that these functions need. Its own may promise
/// that they don't throw.
template <bool IsSure> struct any_box {
  using back = hs::reverse_iterator<int *>;
  using fixed_back = hs::reverse_iterator<const int *>;
  int values[3] = {7, 8, 9};
  constexpr int *begin() noexcept(IsSure) { return values; }
  constexpr const int *begin() const noexcept(IsSure) { return values; }
  constexpr int *end() noexcept(IsSure) { return values + 3; }
  constexpr const int *end() const noexcept(IsSure) { return values + 3; }
  constexpr back rbegin() noexcept(IsSure) { return back(values + 3); }
  constexpr fixed_back rbegin() const noexcept(IsSure) {
    return fixed_back(values + 3);
  }
  constexpr back rend() noexcept(IsSure) { return back(values); }
  constexpr fixed_back rend() const noexcept(IsSure) {
    return fixed_back(values);
  }
  constexpr int *data() noexcept(IsSure) { return values; }
  constexpr const int *data() const noexcept(IsSure) { return values; }
  constexpr unsigned size() const noexcept(IsSure) { return 3; }
  constexpr bool empty() const noexcept(IsSure) { return false; }
};
using box = any_box<false>;
} // namespace

CONSTEXPR_TEST(iterator, goes_from_back_to_front) {
  const auto first = hs::rbegin(numbers);
  const auto last = hs::rend(numbers);
  int sum = 0;
  for (auto it = first; it != last; ++it) {
    sum = sum * 10 + *it;
  }
  CHECK_EQ(sum, 54321);
  CHECK_EQ(last - first, 5);
  CHECK_EQ(first[1], 4);
  CHECK_EQ(*(first + 2), 3);
  CHECK_EQ(*(2 + first), 3);
  CHECK_EQ(*(last - 1), 1);
  CHECK(first < last);
  CHECK(last > first);
  CHECK(first <= first);
  CHECK(last >= first);
  CHECK(first == hs::make_reverse_iterator(numbers + 5));
  auto it = first;
  it += 3;
  CHECK_EQ(*it, 2);
  it -= 1;
  CHECK_EQ(*it--, 3);
  CHECK_EQ(*it++, 4);
  CHECK_EQ(*--it, 4);
  CHECK(it.base() == numbers + 4);
}

CONSTEXPR_TEST(iterator, points_to_members_and_converts) {
  point points[] = {{1}, {2}};
  hs::reverse_iterator<point *> it(points + 2);
  CHECK_EQ(it->x, 2);
  hs::reverse_iterator<const point *> other = it;
  CHECK(other == it);
  ++it;
  other = it;
  CHECK_EQ(other->x, 1);
}
static_assert(!hs::is_convertible_v<hs::reverse_iterator<const int *>,
                                    hs::reverse_iterator<int *>>);
static_assert(!hs::is_convertible_v<int *, hs::reverse_iterator<int *>>);

CONSTEXPR_TEST(iterator, access_to_containers_and_arrays) {
  box b;
  const box &c = b;
  CHECK_EQ(*hs::begin(b), 7);
  CHECK_EQ(hs::end(c) - hs::cbegin(b), 3);
  CHECK_EQ(hs::size(b), 3U);
  CHECK_EQ(hs::ssize(b), 3);
  CHECK(!hs::empty(b));
  CHECK_EQ(hs::data(c)[2], 9);
  *hs::data(b) = 1;
  CHECK_EQ(*hs::cbegin(b), 1);
  static_assert(hs::is_same_v<decltype(hs::cend(b)), const int *>);
  CHECK(hs::cend(b) == hs::end(c));
  CHECK_EQ(hs::size(numbers), 5U);
  CHECK_EQ(hs::ssize(numbers), 5);
  CHECK(!hs::empty(numbers));
  CHECK(hs::data(numbers) == hs::begin(numbers));
  CHECK_EQ(hs::end(numbers) - hs::begin(numbers), 5);
  CHECK_EQ(*hs::crbegin(numbers), 5);
  CHECK_EQ(*(hs::crend(numbers) - 1), 1);
}

CONSTEXPR_TEST(iterator, access_from_the_back) {
  box b;
  const box &c = b;
  CHECK_EQ(*hs::rbegin(b), 9);
  CHECK_EQ(*hs::rbegin(c), 9);
  CHECK_EQ(hs::rend(b) - hs::rbegin(b), 3);
  CHECK_EQ(hs::rend(c) - hs::crbegin(b), 3);
  CHECK(hs::crend(b) == hs::rend(c));
}

namespace {
/// How many of the functions promise for a container that they don't throw.
template <class C> constexpr int count_promises(C container) {
  // A reference, because in C++17 Visual Studio 2019 says that a call never
  // throws if it could be a constant.
  C &b = container;
  const C &c = container;
  const bool promises[] = {
      noexcept(hs::begin(b)),  noexcept(hs::begin(c)),   noexcept(hs::end(b)),
      noexcept(hs::end(c)),    noexcept(hs::cbegin(c)),  noexcept(hs::cend(c)),
      noexcept(hs::rbegin(b)), noexcept(hs::rbegin(c)),  noexcept(hs::rend(b)),
      noexcept(hs::rend(c)),   noexcept(hs::crbegin(c)), noexcept(hs::crend(c)),
      noexcept(hs::size(c)),   noexcept(hs::ssize(c)),   noexcept(hs::empty(c)),
      noexcept(hs::data(b)),   noexcept(hs::data(c)),
  };
  int count = 0;
  for (const bool is_sure : promises) {
    count += is_sure ? 1 : 0;
  }
  return count;
}
} // namespace
static_assert(count_promises(any_box<true>()) == 17);
static_assert(count_promises(box()) == 0);

namespace {
template <class Size> struct sized {
  constexpr Size size() const { return 3; }
};
template <class... Sizes>
constexpr bool have_signed_sizes_of_std =
    (hs::is_same_v<
         decltype(hs::ssize(sized<Sizes>())),
         std::common_type_t<std::ptrdiff_t, std::make_signed_t<Sizes>>> &&
     ...);
} // namespace
static_assert(
    have_signed_sizes_of_std<unsigned char, unsigned short, unsigned,
                             unsigned long, unsigned long long, int, long>);

CONSTEXPR_TEST(iterator, access_to_lists) {
  const std::initializer_list<int> list = {1, 2, 3};
  CHECK_EQ(*hs::rbegin(list), 3);
  CHECK_EQ(*(hs::rend(list) - 1), 1);
  CHECK_EQ(hs::data(list)[1], 2);
}

// At run time only, as the algorithms of std aren't constexpr in C++17.
TEST(iterator, works_in_algorithms_of_std) {
  std::vector<int> v = {3, 1, 2};
  std::sort(hs::rbegin(v), hs::rend(v));
  CHECK_EQ(v[0], 3);
  int array[] = {3, 1, 2};
  std::sort(hs::rbegin(array), hs::rend(array));
  CHECK_EQ(array[0], 3);
  CHECK_EQ(array[2], 1);
  CHECK_EQ(std::distance(hs::rbegin(array), hs::rend(array)), 3);
}

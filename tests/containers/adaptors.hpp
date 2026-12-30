#ifndef HEADSTART_TESTS_CONTAINERS_ADAPTORS_HPP
#define HEADSTART_TESTS_CONTAINERS_ADAPTORS_HPP

/// \file
/// Tests for `stack` and `queue`, which differ only in what they show and what
/// they take away. `Line` is one of them.

#include "nodes.hpp"

#include <headstart/compare.hpp>
#include <headstart/deque.hpp>
#include <headstart/list.hpp>

/// A container that has no more than the standard asks for.
struct plain {
  using value_type = int;
  using reference = int &;
  using const_reference = const int &;
  using size_type = unsigned;
  int row[8] = {};
  unsigned count = 0;

  [[nodiscard]] constexpr bool empty() const { return count == 0; }
  [[nodiscard]] constexpr size_type size() const { return count; }
  constexpr int &front() { return row[0]; }
  constexpr int &back() { return row[count - 1]; }
  [[nodiscard]] constexpr const int &front() const { return row[0]; }
  [[nodiscard]] constexpr const int &back() const { return row[count - 1]; }
  constexpr void push_back(int value) {
    row[count] = value;
    ++count;
  }
  constexpr void pop_back() { --count; }
  constexpr void pop_front() {
    --count;
    for (unsigned i = 0; i < count; ++i) {
      row[i] = row[i + 1];
    }
  }
};
/// Before C++17, emplace_back() gave nothing back.
struct old_fashioned : plain {
  constexpr void emplace_back(int value) { push_back(value); }
};

/// The container in an adaptor.
template <class Adaptor> struct opened : Adaptor {
  static constexpr const typename Adaptor::container_type &
  inside(const Adaptor &one) {
    return one.*(&opened::c);
  }
};
template <class Adaptor> constexpr const auto &inside(const Adaptor &one) {
  return opened<Adaptor>::inside(one);
}

template <template <class...> class Line> HEADSTART_CONSTEXPR20 void is_made() {
  using ints = headstart::deque<int>;
  const int row[] = {1, 2, 3};
  const ints three{1, 2, 3};
  const Line<int> none;
  CHECK(none.empty());
  const Line<int> copy(three);
  CHECK(inside(copy) == three);
  CHECK_EQ(copy.size(), 3U);
  ints given = three;
  const Line<int> moved(static_cast<ints &&>(given));
  CHECK(inside(moved) == three);
  CHECK(given.empty()); // NOLINT(bugprone-use-after-move)
  const Line<int> pointers(row, row + 3);
  CHECK(inside(pointers) == three);
  const Line<int> range(headstart::from_range, row);
  CHECK(inside(range) == three);
  using linked = headstart::list<int>;
  const Line<int, linked> in_a_list(headstart::from_range, three);
  CHECK(inside(in_a_list) == linked{1, 2, 3});
  using line = Line<int>;
  static_assert(!headstart::is_convertible_v<const ints &, line>);
  static_assert(!headstart::is_convertible_v<ints, line>);
  static_assert(!headstart::is_constructible_v<line, int, int>);
}

/// No container is as small as this one, and it works in a constant of C++17.
template <template <class...> class Line>
constexpr void needs_little_of_a_container() {
  const int row[] = {1, 2, 3};
  Line<int, plain> line(headstart::from_range, row);
  line.push(4);
  line.push_range(row);
  CHECK_EQ(line.size(), 7U);
  line.pop();
  CHECK_EQ(line.size(), 6U);
  Line<int, old_fashioned> old;
  old.emplace(5);
  CHECK_EQ(old.size(), 1U);
  static_assert(headstart::is_same_v<decltype(old.emplace(5)), void>);
}

template <template <class...> class Line>
HEADSTART_CONSTEXPR20 void is_made_with_an_allocator() {
  using alloc = booking_allocator<int>;
  using ints = headstart::deque<int, alloc>;
  using line = Line<int, ints>;
  static_assert(headstart::uses_allocator_v<line, alloc>);
  static_assert(!headstart::uses_allocator_v<Line<int, plain>, alloc>);
  static_assert(!headstart::is_constructible_v<Line<int, plain>, alloc>);
  static_assert(!headstart::is_convertible_v<alloc, line>);
  book seen;
  const alloc second(seen, 2);
  const int row[] = {1, 2, 3};
  const ints three({1, 2, 3}, alloc(seen, 1));
  const auto is_right = [&](const line &one) {
    CHECK(inside(one) == three);
    CHECK_EQ(inside(one).get_allocator().number, 2);
  };
  const line none(second);
  CHECK_EQ(inside(none).get_allocator().number, 2);
  is_right(line(three, second));
  is_right(line(ints(three), second));
  const line other(three);
  is_right(line(other, second));
  is_right(line(line(three), second));
  is_right(line(row, row + 3, second));
  is_right(line(headstart::from_range, row, second));
}

template <template <class...> class Line>
HEADSTART_CONSTEXPR20 void takes_elements() {
  Line<int> line;
  const int one = 1;
  line.push(one);
  line.push(2);
  int &made = line.emplace(0);
  made = 3;
  const int more[] = {4, 5};
  line.push_range(more);
  CHECK(inside(line) == headstart::deque<int>{1, 2, 3, 4, 5});
  // An element without copies.
  Line<headstart::unique_ptr<int>> owners;
  owners.push(headstart::make_unique<int>(1));
  owners.emplace(new int(2));
  CHECK_EQ(*inside(owners).back(), 2);
  Line<headstart::unique_ptr<int>> others;
  others = static_cast<Line<headstart::unique_ptr<int>> &&>(owners);
  CHECK_EQ(others.size(), 2U);
}

template <template <class...> class Line>
HEADSTART_CONSTEXPR20 void compares_its_container() {
  const int row[] = {1, 2, 3};
  const Line<int> three(row, row + 3);
  const Line<int> two(row, row + 2);
  const Line<int> same = three;
  CHECK(three == same);
  CHECK(three != two);
  CHECK(two < three);
  CHECK(three > two);
  CHECK(two <= three);
  CHECK(three >= same);
  CHECK(!(three == two || three != same || three < two || two > three));
#if HEADSTART_CONCEPTS && HEADSTART_SPACESHIP
  CHECK((two <=> three) < 0);
  static_assert(headstart::is_same_v<decltype(two <=> three),
                                     headstart::strong_ordering>);
#endif
}

template <template <class...> class Line>
HEADSTART_CONSTEXPR20 void exchanges() {
  const int row[] = {1, 2, 3};
  Line<int> three(row, row + 3);
  Line<int> one(row, row + 1);
  three.swap(one);
  CHECK_EQ(one.size(), 3U);
  swap(three, one);
  CHECK_EQ(three.size(), 3U);
  static_assert(noexcept(three.swap(one)) && noexcept(swap(three, one)));
}

#endif

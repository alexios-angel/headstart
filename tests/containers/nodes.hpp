#ifndef HEADSTART_TESTS_CONTAINERS_NODES_HPP
#define HEADSTART_TESTS_CONTAINERS_NODES_HPP

/// \file
/// What the tests of containers with nodes share.

#include "allocators.hpp"
#include "check.hpp"

#include <headstart/memory.hpp>
#include <headstart/type_traits.hpp>

/// What the allocators with each number have given away: blocks of memory, and
/// elements that live.
struct book {
  int blocks[8] = {};
  int living[8] = {};

  [[nodiscard]] constexpr int all_blocks() const {
    int sum = 0;
    for (const int one : blocks) {
      sum += one;
    }
    return sum;
  }
  [[nodiscard]] constexpr int all_living() const {
    int sum = 0;
    for (const int one : living) {
      sum += one;
    }
    return sum;
  }
};

/// An allocator with a number, which writes into a book. Only one with the same
/// number can give back what it has allocated. `Follows` says when it goes
/// along with the elements.
template <class T, int Follows = never> struct booking_allocator {
  using value_type = T;
  using propagate_on_container_copy_assignment =
      headstart::bool_constant<(Follows & copies) != 0>;
  using propagate_on_container_move_assignment =
      headstart::bool_constant<(Follows & moves) != 0>;
  using propagate_on_container_swap =
      headstart::bool_constant<(Follows & swaps) != 0>;
  template <class U> struct rebind {
    using other = booking_allocator<U, Follows>;
  };

  book *in;
  int number;

  constexpr explicit booking_allocator(book &to, int as)
      : in(&to), number(as) {}
  template <class U>
  constexpr booking_allocator(const booking_allocator<U, Follows> &other)
      : in(other.in), number(other.number) {}

  [[nodiscard]] constexpr T *allocate(headstart::size_t count) {
    ++in->blocks[number];
    return headstart::allocator<T>().allocate(count);
  }
  constexpr void deallocate(T *place, headstart::size_t count) {
    --in->blocks[number];
    CHECK(in->blocks[number] >= 0);
    headstart::allocator<T>().deallocate(place, count);
  }
  template <class U, class... Args>
  constexpr void construct(U *place, Args &&...args) {
    headstart::construct_at(place, static_cast<Args &&>(args)...);
    ++in->living[number];
  }
  template <class U> constexpr void destroy(U *place) {
    headstart::destroy_at(place);
    --in->living[number];
    CHECK(in->living[number] >= 0);
  }
  friend constexpr bool operator==(const booking_allocator &a,
                                   const booking_allocator &b) {
    return a.number == b.number;
  }
  friend constexpr bool operator!=(const booking_allocator &a,
                                   const booking_allocator &b) {
    return a.number != b.number;
  }
};

/// Whether one can walk through a container from the back to the front.
template <class C, class = void> inline constexpr bool goes_back = false;
template <class C>
inline constexpr bool
    goes_back<C, headstart::void_t<typename C::reverse_iterator>> = true;

/// All six comparisons of two containers, of which the first is smaller.
template <class C> constexpr void is_smaller(const C &small, const C &large) {
  CHECK(small != large);
  CHECK(!(small == large));
  CHECK(small < large);
  CHECK(small <= large);
  CHECK(large > small);
  CHECK(large >= small);
  CHECK(!(large < small));
  CHECK(!(large <= small));
  CHECK(!(small > large));
  CHECK(!(small >= large));
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
  CHECK((small <=> large) < 0);
  CHECK((large <=> small) > 0);
  CHECK((small <=> small) == 0);
#endif
}

#if HEADSTART_EXCEPTIONS
/// An element that counts how many of its kind live, and that can't be copied,
/// or compared, any more when `copies_left`, or `compares_left`, is used up.
struct fragile {
  static inline int living = 0;
  static inline int copies_left = 1000;
  static inline int compares_left = 1000;
  int value;

  fragile(int number) : value(number) { ++living; }
  fragile(const fragile &other) : value(other.value) {
    use_up(copies_left);
    ++living;
  }
  fragile &operator=(const fragile &other) {
    use_up(copies_left);
    value = other.value;
    return *this;
  }
  ~fragile() { --living; }
  friend bool operator==(const fragile &a, const fragile &b) {
    use_up(compares_left);
    return a.value == b.value;
  }
  friend bool operator<(const fragile &a, const fragile &b) {
    use_up(compares_left);
    return a.value < b.value;
  }
  static void use_up(int &left) {
    if (--left < 0) {
      throw 1;
    }
  }
  static void refill() {
    copies_left = 1000;
    compares_left = 1000;
  }
};

/// Lets an action fail after so many copies and as many comparisons, and says
/// whether it did. `make` gives a new container, and `check` looks at it after
/// a failure.
template <class Make, class Action, class Check>
bool fails_after(int allowed, Make make, Action action, Check check) {
  bool failed = false;
  auto all = make();
  const int before = fragile::living;
  fragile::copies_left = allowed;
  fragile::compares_left = allowed;
  try {
    action(all);
  } catch (int) {
    failed = true;
  }
  fragile::refill();
  if (failed) {
    check(all, before);
  }
  return failed;
}
/// Lets it fail at its first copy or comparison, at its second and at each
/// later one, until none is left. Gives how often it failed.
template <class Make, class Action, class Check>
int fails_well(Make make, Action action, Check check) {
  int failures = 0;
  while (fails_after(failures, make, action, check)) {
    CHECK_EQ(fragile::living, 0);
    ++failures;
  }
  CHECK_EQ(fragile::living, 0);
  return failures;
}
#endif

#endif

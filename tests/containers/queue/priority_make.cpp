// All ways to make a priority queue.
#include "../adaptors.hpp"

#include <headstart/functional.hpp>
#include <headstart/queue.hpp>

namespace hs = headstart;

namespace {
/// Compares by the last digit, or by all, so an object of it matters.
struct by_digit {
  int base;
  constexpr by_digit() : base(100) {}
  constexpr explicit by_digit(int modulus) : base(modulus) {}
  constexpr bool operator()(int a, int b) const { return a % base < b % base; }
};
using by_digit_first = hs::priority_queue<int, hs::vector<int>, by_digit>;

/// Whether the elements come out in this order.
template <class Queue>
HEADSTART_CONSTEXPR20 void gives(const Queue &given,
                                 std::initializer_list<int> right) {
  Queue all = given;
  CHECK_EQ(all.size(), right.size());
  for (const int one : right) {
    CHECK_EQ(all.top(), one);
    all.pop();
  }
  CHECK(all.empty());
}
constexpr int row[] = {31, 12, 23};
} // namespace

CONSTEXPR_20_TEST(priority_queue, is_made) {
  using ints = hs::priority_queue<int>;
  const hs::vector<int> three(row, row + 3);
  gives(ints(), {});
  gives(ints(hs::less<int>()), {});
  gives(ints(hs::less<int>(), three), {31, 23, 12});
  gives(ints(hs::less<int>(), {5, 7, 6}), {7, 6, 5});
  gives(ints(row, row + 3), {31, 23, 12});
  gives(ints(row, row + 3, hs::less<int>(), three), {31, 31, 23, 23, 12, 12});
  gives(ints(row, row + 3, hs::less<int>(), {40}), {40, 31, 23, 12});
  gives(ints(hs::from_range, three), {31, 23, 12});
  static_assert(!hs::is_convertible_v<hs::less<int>, ints>);
}

CONSTEXPR_20_TEST(priority_queue, is_made_with_a_comparison) {
  const hs::vector<int> three(row, row + 3);
  const by_digit last(10);
  gives(by_digit_first(last, three), {23, 12, 31});
  gives(by_digit_first(last, hs::vector<int>(three)), {23, 12, 31});
  gives(by_digit_first(row, row + 3), {31, 23, 12});
  gives(by_digit_first(row, row + 3, last), {23, 12, 31});
  gives(by_digit_first(row, row + 3, last, {15}), {15, 23, 12, 31});
  gives(by_digit_first(hs::from_range, three, last), {23, 12, 31});
  by_digit_first later(last);
  later.push_range(row);
  gives(later, {23, 12, 31});
  const auto back = [](int a, int b) { return b < a; };
  hs::priority_queue<int, hs::vector<int>, bool (*)(int, int)> pointer(back);
  pointer.push_range(row);
  gives(pointer, {12, 23, 31});
}

CONSTEXPR_20_TEST(priority_queue, is_made_with_an_allocator) {
  using alloc = booking_allocator<int>;
  using ints = hs::vector<int, alloc>;
  using line = hs::priority_queue<int, ints, by_digit>;
  static_assert(hs::uses_allocator_v<line, alloc>);
  static_assert(!hs::is_constructible_v<hs::priority_queue<int, plain>, alloc>);
  book seen;
  const alloc second(seen, 2);
  const by_digit last(10);
  const ints three({31, 12, 23}, alloc(seen, 1));
  const auto has = [&](const line &one, std::initializer_list<int> right) {
    CHECK_EQ(inside(one).get_allocator().number, 2);
    gives(one, right);
  };
  has(line(second), {});
  has(line(last, second), {});
  has(line(last, three, second), {23, 12, 31});
  has(line(last, ints(three), second), {23, 12, 31});
  const line other(last, three);
  has(line(other, second), {23, 12, 31});
  has(line(line(other), second), {23, 12, 31});
  has(line(row, row + 3, second), {31, 23, 12});
  has(line(row, row + 3, last, second), {23, 12, 31});
  has(line(row, row + 2, last, three, second), {23, 12, 12, 31, 31});
  has(line(row, row + 2, last, ints(three), second), {23, 12, 12, 31, 31});
  has(line(hs::from_range, row, last, second), {23, 12, 31});
  has(line(hs::from_range, row, second), {31, 23, 12});
}

CONSTEXPR_20_TEST(priority_queue, finds_its_type) {
  using by = hs::greater<int>;
  using ints = hs::vector<int>;
  using line = hs::priority_queue<int, ints, by>;
  const hs::priority_queue container(by(), ints(row, row + 3));
  static_assert(hs::is_same_v<decltype(container), const line>);
  const hs::priority_queue pointers(row, row + 3);
  static_assert(
      hs::is_same_v<decltype(pointers), const hs::priority_queue<int>>);
  const hs::priority_queue compared(row, row + 3, by());
  static_assert(hs::is_same_v<decltype(compared), const line>);
  const hs::priority_queue all(row, row + 3, by(), ints());
  static_assert(hs::is_same_v<decltype(all), const line>);
  const hs::priority_queue range(hs::from_range, row);
  static_assert(hs::is_same_v<decltype(range), const hs::priority_queue<int>>);
  const hs::priority_queue compared_range(hs::from_range, row, by());
  static_assert(hs::is_same_v<decltype(compared_range), const line>);
  const hs::priority_queue copy = all;
  static_assert(hs::is_same_v<decltype(copy), const line>);
  CHECK_EQ(container.size() + pointers.size() + compared.size(), 9U);
  CHECK_EQ(range.size() + compared_range.size() + copy.size(), 9U);
}

CONSTEXPR_20_TEST(priority_queue, finds_its_type_with_an_allocator) {
  using by = hs::greater<int>;
  using alloc = booking_allocator<int>;
  using ints = hs::vector<int, alloc>;
  using line = hs::priority_queue<int, ints, by>;
  using usual = hs::priority_queue<int, ints>;
  book seen;
  const alloc with(seen, 1);
  const hs::priority_queue container(by(), ints(with), with);
  static_assert(hs::is_same_v<decltype(container), const line>);
  const hs::priority_queue pointers(row, row + 3, with);
  static_assert(hs::is_same_v<decltype(pointers), const usual>);
  const hs::priority_queue compared(row, row + 3, by(), with);
  static_assert(hs::is_same_v<decltype(compared), const line>);
  const hs::priority_queue all(row, row + 3, by(), ints(with), with);
  static_assert(hs::is_same_v<decltype(all), const line>);
  const hs::priority_queue compared_range(hs::from_range, row, by(), with);
  static_assert(hs::is_same_v<decltype(compared_range), const line>);
  const hs::priority_queue range(hs::from_range, row, with);
  static_assert(hs::is_same_v<decltype(range), const usual>);
  const hs::priority_queue other(range, with);
  static_assert(hs::is_same_v<decltype(other), const usual>);
  CHECK_EQ(container.size() + pointers.size() + compared.size(), 6U);
  CHECK_EQ(all.size() + compared_range.size() + other.size(), 9U);
}

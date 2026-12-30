// for_each, for_each_n, transform, generate, generate_n, replace and
// replace_if.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>

namespace hs = headstart;
using kinds::careful;
using kinds::level;
using kinds::place;

namespace {
/// Adds up what it is called with, and changes it.
struct summing {
  int sum = 0;
  constexpr void operator()(int &x) {
    sum = (sum * 10) + x;
    x = -x;
  }
};
/// Gives 1, 2, 3 and so on.
struct counting {
  int last = 0;
  constexpr int operator()() { return ++last; }
};
} // namespace

CONSTEXPR_TEST(algorithm, calls_a_function_for_each) {
  kinds::each<level::input>([](auto it) {
    int row[] = {1, 2, 3, 4};
    CHECK_EQ(hs::for_each(it(row + 0), it(row + 3), summing()).sum, 123);
    CHECK(kinds::holds(row, {-1, -2, -3, 4}));
    CHECK_EQ(hs::for_each(it(row + 3), it(row + 3), summing{7}).sum, 7);
    int sum = 0;
    const auto add = [&sum](int x) { sum += x; };
    CHECK(place(hs::for_each_n(it(row + 1), kinds::amount{3}, add)) == row + 4);
    CHECK_EQ(sum, -1);
    CHECK(place(hs::for_each_n(it(row + 1), 0, add)) == row + 1);
  });
}
CONSTEXPR_TEST(algorithm, transforms_with_all_kinds) {
  kinds::each<level::input>([](auto it) {
    int row[] = {1, 2, 3, 4};
    long made[] = {0, 0, 0, 0, 9};
    const auto square = [](int x) { return x * x; };
    CHECK(place(hs::transform(it(row + 0), it(row + 4), it(made + 0),
                              square)) == made + 4);
    CHECK(kinds::holds(made, {1, 4, 9, 16, 9}));
    const auto less = [](long a, int b) { return a - b; };
    // The result takes the place of what it is made of.
    CHECK(place(hs::transform(it(made + 0), it(made + 3), it(row + 1),
                              it(made + 0), less)) == made + 3);
    CHECK(kinds::holds(made, {-1, 1, 5, 16, 9}));
    CHECK(place(hs::transform(it(row + 0), it(row + 0), it(made + 0),
                              square)) == made);
  });
}
CONSTEXPR_TEST(algorithm, generates_with_all_kinds) {
  kinds::each<level::input>([](auto it) {
    int row[5] = {};
    hs::generate(it(row + 1), it(row + 4), counting());
    CHECK(kinds::holds(row, {0, 1, 2, 3, 0}));
    CHECK(place(hs::generate_n(it(row + 0), kinds::amount{2}, counting{4})) ==
          row + 2);
    CHECK(place(hs::generate_n(it(row + 4), 0, counting())) == row + 4);
    CHECK(place(hs::generate_n(it(row + 4), -3, counting())) == row + 4);
    CHECK(kinds::holds(row, {5, 6, 2, 3, 0}));
  });
}
CONSTEXPR_TEST(algorithm, replaces_with_all_kinds) {
  kinds::each<level::forward>([](auto it) {
    careful row[] = {{1}, {2}, {1}, {3}, {1}};
    hs::replace(it(row + 0), it(row + 4), careful(1), careful(7));
    CHECK(kinds::holds(
        row, {careful(7), careful(2), careful(7), careful(3), careful(1)}));
    const auto is_odd = [](const careful &x) {
      return kinds::answer{x.value % 2 != 0};
    };
    hs::replace_if(it(row + 1), it(row + 5), is_odd, careful(0));
    CHECK(kinds::holds(
        row, {careful(7), careful(2), careful(0), careful(0), careful(0)}));
    int numbers[] = {1, 2, 1};
    hs::replace(it(numbers + 0), it(numbers + 3), 1, 5);
    CHECK(kinds::holds(numbers, {5, 2, 5}));
  });
}

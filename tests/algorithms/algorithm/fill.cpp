// fill and fill_n.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/cstddef.hpp>

#include <iterator>
#include <vector>

namespace hs = headstart;
using kinds::careful;
using kinds::level;
using kinds::place;

namespace {
enum class color : unsigned char { red, green };

/// Fills some elements in the middle, and looks at all of them.
template <class T, class Value>
constexpr void check_fill(Value value, T expected) {
  T row[20] = {};
  for (int count = 0; count < 18; ++count) {
    hs::fill(row, row + 20, T());
    hs::fill(row + 1, row + 1 + count, value);
    for (int i = 0; i < 20; ++i) {
      CHECK(row[i] == (i >= 1 && i <= count ? expected : T()));
    }
    hs::fill(row, row + 20, T());
    CHECK(hs::fill_n(row + 1, count, value) == row + 1 + count);
    for (int i = 0; i < 20; ++i) {
      CHECK(row[i] == (i >= 1 && i <= count ? expected : T()));
    }
  }
}
} // namespace

CONSTEXPR_TEST(algorithm, fills_with_all_kinds) {
  kinds::each<level::forward>([](auto it) {
    int row[] = {1, 2, 3, 4};
    hs::fill(it(row + 1), it(row + 3), 7);
    CHECK(kinds::holds(row, {1, 7, 7, 4}));
    hs::fill(it(row), it(row), 9);
    CHECK(kinds::holds(row, {1, 7, 7, 4}));
  });
  kinds::each<level::input>([](auto it) {
    int row[] = {1, 2, 3, 4};
    CHECK(place(hs::fill_n(it(row), 2, 5)) == row + 2);
    CHECK(kinds::holds(row, {5, 5, 3, 4}));
    CHECK(place(hs::fill_n(it(row), 0, 6)) == row);
    CHECK(place(hs::fill_n(it(row), -3, 6)) == row);
    CHECK(place(hs::fill_n(it(row), kinds::amount{1}, 6)) == row + 1);
    CHECK(place(hs::fill_n(it(row + 1), 1U, 8)) == row + 2);
    CHECK(kinds::holds(row, {6, 8, 3, 4}));
  });
}

CONSTEXPR_TEST(algorithm, fills_bytes) {
  check_fill<char>('x', 'x');
  check_fill<unsigned char>(200, static_cast<unsigned char>(200));
  check_fill<signed char>(-1, static_cast<signed char>(-1));
  check_fill<bool>(true, true);
  check_fill<bool>(2, true); // Not a byte with the value 2.
}
CONSTEXPR_TEST(algorithm, fills_other_types) {
  check_fill<color>(color::green, color::green);
  check_fill<hs::byte>(hs::byte{3}, hs::byte{3});
  check_fill<short>(-300, static_cast<short>(-300));
  check_fill<int>(-5, -5);
  check_fill<long long>(7, 7LL);
  check_fill<double>(1.5, 1.5);
}
CONSTEXPR_TEST(algorithm, fills_pointers_and_objects) {
  const int one = 1;
  const int *pointers[3] = {&one, &one, &one};
  hs::fill(pointers, pointers + 2, nullptr);
  CHECK(pointers[1] == nullptr && pointers[2] == &one);
  careful row[3] = {1, 2, 3};
  hs::fill(row + 1, row + 3, careful(9));
  CHECK(kinds::holds(row, {careful(1), careful(9), careful(9)}));
}

CONSTEXPR_TEST(algorithm, fills_with_one_of_the_elements) {
  int row[] = {1, 2, 3, 4};
  hs::fill(row, row + 4, row[2]);
  CHECK(kinds::holds(row, {3, 3, 3, 3}));
  int *const nowhere = nullptr;
  hs::fill(nowhere, nowhere, 1);
  CHECK(hs::fill_n(nowhere, 0, 1) == nullptr);
}

// At run time only, as a vector needs memory.
TEST(algorithm, fills_behind_a_vector) {
  std::vector<int> v = {1};
  hs::fill_n(std::back_inserter(v), 3, 5);
  CHECK(v == std::vector<int>({1, 5, 5, 5}));
}

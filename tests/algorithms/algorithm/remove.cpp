// remove and remove_if.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>

#include <memory>
#include <vector>

namespace hs = headstart;
using kinds::careful;
using kinds::level;
using kinds::place;

CONSTEXPR_TEST(algorithm, removes_with_all_kinds) {
  kinds::each<level::forward>([](auto it) {
    int row[] = {1, 2, 1, 3, 1, 1, 4};
    CHECK(place(hs::remove(it(row), it(row + 7), 1)) == row + 3);
    CHECK(row[0] == 2 && row[1] == 3 && row[2] == 4);
    int other[] = {1, 2, 1, 3, 1, 1, 4};
    const auto odd = [](int x) { return kinds::answer{x % 2 != 0}; };
    CHECK(place(hs::remove_if(it(other), it(other + 7), odd)) == other + 2);
    CHECK(other[0] == 2 && other[1] == 4);
    CHECK(place(hs::remove(it(row), it(row + 3), 9)) == row + 3);
    CHECK(place(hs::remove(it(row), it(row), 2)) == row);
  });
}

namespace {
/// Removes the numbers from a row whose bits are set.
constexpr void check_choice(unsigned gone) {
  int row[6] = {};
  int expected[6] = {};
  int left = 0;
  for (int i = 0; i < 6; ++i) {
    row[i] = i;
    if ((gone >> i & 1U) == 0) {
      expected[left++] = i;
    }
  }
  int *const end = hs::remove_if(
      row, row + 6, [gone](int x) { return (gone >> x & 1U) != 0; });
  CHECK(end == row + left);
  CHECK(hs::equal(row, end, expected));
}
} // namespace

CONSTEXPR_TEST(algorithm, removes_every_choice) {
  for (unsigned gone = 0; gone < 64; ++gone) {
    check_choice(gone);
  }
}

// At run time simple elements take another way, if they are side by side.
CONSTEXPR_TEST(algorithm, removes_simple_elements) {
  const double row[] = {1, 2, 1, 3, 1};
  double other[] = {1, 2, 1, 3, 1};
  CHECK(hs::remove(other, other + 5, 1) == other + 2);
  CHECK(other[0] == 2 && other[1] == 3);
  hs::copy(row, row + 5, other);
  CHECK(hs::remove(other + 1, other + 4, 3) == other + 3);
  CHECK(hs::equal(other, other + 3, row) && other[4] == 1);
}
CONSTEXPR_TEST(algorithm, removes_one_of_the_elements) {
  int row[] = {1, 2, 1, 3};
  CHECK(hs::remove(row, row + 4, row[0]) == row + 2);
  CHECK(row[0] == 2 && row[1] == 3);
}

// A text is known by its place here, so no copy of it may be compared.
CONSTEXPR_TEST(algorithm, removes_a_text_by_its_place) {
  constexpr const char (&text)[2] = "a";
  const char *row[] = {nullptr, text, nullptr};
  CHECK(hs::remove(row, row + 3, text) == row + 2);
}

CONSTEXPR_TEST(algorithm, asks_once_for_each_element) {
  const int from[] = {1, 2, 1, 3};
  careful row[] = {1, 2, 1, 3};
  int asked = 0;
  careful *const end = hs::remove_if(row, row + 4, [&](const careful &x) {
    CHECK(!x.is_moved);
    CHECK_EQ(x.value, from[asked]);
    ++asked;
    return x.value == 1;
  });
  CHECK_EQ(asked, 4);
  CHECK(end == row + 2);
  CHECK(row[0] == careful(2) && row[1] == careful(3));
}

// At run time only, as they need memory.
TEST(algorithm, removes_what_can_only_move) {
  std::vector<std::unique_ptr<int>> row(4);
  row[1] = std::make_unique<int>(5);
  row[3] = std::make_unique<int>(6);
  row.erase(hs::remove(row.begin(), row.end(), nullptr), row.end());
  CHECK_EQ(row.size(), 2U);
  CHECK(*row[0] == 5 && *row[1] == 6);
}

// min, max, minmax and clamp.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/type_traits.hpp>

namespace hs = headstart;

namespace {
/// Two of them can be the same number and still be different ones.
struct card {
  int number;
  int color;
};
constexpr auto by_number = [](const card &a, const card &b) {
  return kinds::answer{a.number < b.number};
};
constexpr card two_red = {2, 0};
constexpr card two_blue = {2, 1};
constexpr card nine = {9, 0};

constexpr bool are(const hs::pair<const card &, const card &> &both,
                   const card &first, const card &second) {
  return &both.first == &first && &both.second == &second;
}
} // namespace

CONSTEXPR_TEST(algorithm, chooses_the_smaller_and_the_larger) {
  const int a = 1;
  const int b = 2;
  CHECK(&(hs::min)(a, b) == &a && &(hs::min)(b, a) == &a);
  CHECK(&(hs::max)(a, b) == &b && &(hs::max)(b, a) == &b);
  const auto both = hs::minmax(b, a);
  CHECK(&both.first == &a && &both.second == &b);
  static_assert(
      hs::is_same_v<decltype(both), const hs::pair<const int &, const int &>>);
  CHECK_EQ((hs::min)(1.5, 0.5), 0.5);
  CHECK_EQ((hs::max<long>)(3, 5L), 5L);
}

CONSTEXPR_TEST(algorithm, prefers_the_first_of_two_equal_ones) {
  CHECK(&(hs::min)(two_red, two_blue, by_number) == &two_red);
  CHECK(&(hs::max)(two_red, two_blue, by_number) == &two_red);
  CHECK(&(hs::max)(two_red, nine, by_number) == &nine);
  CHECK(are(hs::minmax(two_red, two_blue, by_number), two_red, two_blue));
  CHECK_EQ((hs::min)({nine, two_blue, two_red}, by_number).color, 1);
  CHECK_EQ((hs::max)({two_blue, two_red}, by_number).color, 1);
  // The last of the largest, unlike max.
  CHECK_EQ(hs::minmax({two_blue, two_red}, by_number).first.color, 1);
  CHECK_EQ(hs::minmax({two_blue, two_red}, by_number).second.color, 0);
}

CONSTEXPR_TEST(algorithm, chooses_from_a_list) {
  CHECK_EQ((hs::min)({3, 1, 2}), 1);
  CHECK_EQ((hs::max)({3, 1, 2}), 3);
  CHECK_EQ((hs::min)({7}), 7);
  CHECK_EQ((hs::max)({7}), 7);
  CHECK_EQ((hs::max)({1, 2, 9}), 9);
}

namespace {
/// Whether these are the first of the smallest cards and the last of the
/// largest ones. The color says which place a card has in its row.
constexpr void check_ends(const hs::pair<card, card> &ends, const card *row,
                          int count) {
  for (const card *one = row; one != row + count; ++one) {
    CHECK(one->number > ends.first.number ||
          (one->number == ends.first.number && one->color >= ends.first.color));
    CHECK(
        one->number < ends.second.number ||
        (one->number == ends.second.number && one->color <= ends.second.color));
  }
}
} // namespace

// All rows of numbers from 0 to 2.
CONSTEXPR_TEST(algorithm, finds_both_ends_of_a_list) {
  for (int number = 0; number < 3 * 3 * 3 * 3 * 3; ++number) {
    const card row[] = {{number % 3, 0},
                        {number / 3 % 3, 1},
                        {number / 9 % 3, 2},
                        {number / 27 % 3, 3},
                        {number / 81, 4}};
    int asked = 0;
    const auto less = [&asked](const card &x, const card &y) {
      ++asked;
      return x.number < y.number;
    };
    check_ends(hs::minmax({row[0], row[1], row[2], row[3], row[4]}, less), row,
               5);
    CHECK_EQ(asked, 6); // Three for every two elements but the first.
    check_ends(hs::minmax({row[0], row[1], row[2], row[3]}, less), row, 4);
    CHECK_EQ(asked, 6 + 4);
  }
  CHECK_EQ(hs::minmax({4}).second, 4);
}

CONSTEXPR_TEST(algorithm, clamps) {
  const int value = 5;
  const int low = 1;
  const int high = 9;
  const int nothing = 0;
  CHECK(&hs::clamp(value, low, high) == &value);
  CHECK(&hs::clamp(nothing, low, high) == &low);
  CHECK(&hs::clamp(high, low, value) == &value);
  CHECK(&hs::clamp(two_red, two_blue, nine, by_number) == &two_red);
  CHECK(&hs::clamp(two_red, two_blue, two_blue, by_number) == &two_red);
  CHECK(&hs::clamp(two_red, nine, nine, by_number) == &nine);
}

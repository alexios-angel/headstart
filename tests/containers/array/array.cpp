#include "check.hpp"

#include <headstart/array.hpp>
#include <headstart/memory.hpp>
#include <headstart/type_traits.hpp>
#include <headstart/utility.hpp>

namespace hs = headstart;

CONSTEXPR_TEST(array, knows_its_elements) {
  hs::array<int, 4> row = {1, 2, 3};
  CHECK(row.size() == 4 && row.max_size() == 4 && !row.empty());
  CHECK(row[0] == 1 && row[3] == 0);
  row[3] = 4;
  row.at(1) = 20;
  CHECK(row.front() == 1 && row.back() == 4 && row.at(1) == 20);
  CHECK(row.data() == &row[0] && row.end() - row.begin() == 4);
  const auto &fixed = row;
  CHECK(fixed.front() == 1 && fixed.back() == 4 && fixed.at(2) == 3);
  CHECK(fixed.data() == row.data() && fixed[1] == 20);
  int sum = 0;
  for (const int number : fixed) {
    sum += number;
  }
  CHECK_EQ(sum, 28);
  CHECK(*row.rbegin() == 4 && *(row.rend() - 1) == 1);
  CHECK(fixed.rend() - fixed.rbegin() == 4);
  CHECK(row.crend() - row.crbegin() == 4 && row.cend() - row.cbegin() == 4);
}

CONSTEXPR_TEST(array, counts_what_is_in_braces) {
  constexpr hs::array row = {2, 3, 5};
  static_assert(hs::is_same_v<decltype(row), const hs::array<int, 3>>);
  static_assert(hs::tuple_size_v<decltype(row)> == 3);
  static_assert(
      hs::is_same_v<hs::tuple_element_t<1, decltype(row)>, const int>);
  static_assert(sizeof(hs::array<char, 5>) == 5);
  static_assert(hs::is_trivially_copyable_v<hs::array<int, 5>>);
  const auto [a, b, c] = row;
  CHECK(a == 2 && b == 3 && c == 5);
  static_assert(hs::get<2>(row) == 5);
}

CONSTEXPR_TEST(array, may_be_empty) {
  struct never_made {
    never_made() = delete;
  };
  hs::array<never_made, 0> none = {};
  CHECK(none.empty() && none.begin() == none.end() && none.data() == nullptr);
  hs::array<never_made, 0> other = {{}};
  none.swap(other);
  hs::swap(none, other);
  hs::array<int, 0> numbers{};
  numbers.fill(3);
  CHECK(numbers == (hs::array<int, 0>{}) && !(numbers < numbers));
  CHECK(numbers.rbegin() == numbers.rend());
}

CONSTEXPR_TEST(array, fills_and_swaps) {
  hs::array<int, 3> a = {};
  a.fill(7);
  CHECK(a == (hs::array<int, 3>{7, 7, 7}));
  hs::array<int, 3> b = {1, 2, 3};
  hs::swap(a, b);
  CHECK(a[2] == 3 && b[2] == 7);
  a.swap(b);
  CHECK(a[0] == 7 && b[0] == 1);
  static_assert(noexcept(a.swap(b)));
  struct stays {
    stays() = default;
    stays(const stays &) = delete;
  };
  static_assert(!hs::is_swappable_v<hs::array<stays, 2>>);
  static_assert(hs::is_swappable_v<hs::array<stays, 0>>);
}

CONSTEXPR_TEST(array, is_compared_like_words) {
  constexpr hs::array<int, 3> a = {1, 2, 3};
  constexpr hs::array<int, 3> b = {1, 3, 0};
  CHECK(a == a && a != b && a < b && b > a && a <= b && a <= a && b >= a);
  CHECK(!(b == a) && !(a != a) && !(b < a) && !(a > b) && !(b <= a));
}

CONSTEXPR_TEST(array, gives_its_parts) {
  hs::array<int, 2> row = {1, 2};
  hs::get<0>(row) = 5;
  CHECK_EQ(row[0], 5);
  static_assert(hs::is_same_v<decltype(hs::get<0>(row)), int &>);
  static_assert(hs::is_same_v<decltype(hs::get<0>(hs::move(row))), int &&>);
  const auto &fixed = row;
  static_assert(hs::is_same_v<decltype(hs::get<0>(fixed)), const int &>);
  static_assert(
      hs::is_same_v<decltype(hs::get<0>(hs::move(fixed))), const int &&>);
  CHECK(hs::get<1>(hs::move(fixed)) == 2 && hs::get<1>(hs::move(row)) == 2);
}

CONSTEXPR_TEST(array, is_made_of_a_row) {
  constexpr auto text = hs::to_array("abc");
  static_assert(text.size() == 4 && text[2] == 'c' && text[3] == '\0');
  const auto numbers = hs::to_array({1L, 2L});
  static_assert(hs::is_same_v<decltype(numbers), const hs::array<long, 2>>);
  CHECK_EQ(numbers[1], 2L);
  int row[] = {4, 5};
  auto copy = hs::to_array(row);
  copy[0] = 9;
  CHECK(row[0] == 4 && copy[1] == 5);
}

CONSTEXPR_20_TEST(array, moves_what_it_is_made_of) {
  hs::unique_ptr<int> row[] = {hs::make_unique<int>(1),
                               hs::make_unique<int>(2)};
  const auto taken = hs::to_array(hs::move(row));
  CHECK(row[0] == nullptr && *taken[1] == 2);
}

#if HEADSTART_EXCEPTIONS
// A constant can catch an exception only in C++26.
TEST(array, throws_at_a_place_behind_the_end) {
  hs::array<int, 2> row = {1, 2};
  int thrown = 0;
  try {
    static_cast<void>(row.at(2));
  } catch (const hs::out_of_range &) {
    ++thrown;
  }
  try {
    static_cast<void>(hs::as_const(row).at(5));
  } catch (const hs::out_of_range &) {
    ++thrown;
  }
  CHECK_EQ(thrown, 2);
}
#endif

#if HEADSTART_CONCEPTS && HEADSTART_SPACESHIP
#include <compare>

struct only_less {
  int number;
  constexpr bool operator<(const only_less &other) const {
    return number < other.number;
  }
};
CONSTEXPR_TEST(array, has_an_order) {
  constexpr hs::array<int, 2> a = {1, 2};
  constexpr hs::array<int, 2> b = {1, 3};
  CHECK((a <=> b) < 0 && (b <=> a) > 0 && (a <=> a) == 0);
  static_assert(hs::is_same_v<decltype(a <=> b), std::strong_ordering>);
  constexpr hs::array<only_less, 1> c = {{{1}}};
  constexpr hs::array<only_less, 1> d = {{{2}}};
  CHECK((c <=> d) < 0);
}
#endif

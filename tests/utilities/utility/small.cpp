// The functions of <utility> that aren't about pairs.
#include "check.hpp"

#include <headstart/utility.hpp>

namespace hs = headstart;

namespace {

struct own_swap {
  int value;
  friend constexpr void swap(own_swap &a, own_swap &b) noexcept {
    a.value = 7;
    b.value = 7;
  }
};
struct throws {
  constexpr throws() = default;
  constexpr throws(const throws &) {}
  constexpr throws(throws &&) noexcept(false) {}
};
enum class color : unsigned char { red = 3 };

CONSTEXPR_TEST(utility, swaps) {
  int a = 1;
  int b = 2;
  hs::swap(a, b);
  CHECK(a == 2 && b == 1);
  int left[2][2] = {{1, 2}, {3, 4}};
  int right[2][2] = {{5, 6}, {7, 8}};
  hs::swap(left, right);
  CHECK(left[1][0] == 7 && right[0][1] == 2);
  own_swap own[2] = {{1}, {2}};
  own_swap other[2] = {{3}, {4}};
  hs::swap(own, other); // Arrays use the swap of their elements.
  CHECK(own[0].value == 7 && other[1].value == 7);
}

CONSTEXPR_TEST(utility, exchanges) {
  int value = 1;
  CHECK(hs::exchange(value, 5) == 1);
  CHECK(value == 5);
}

CONSTEXPR_TEST(utility, moves) {
  int value = 1;
  const int fixed = 2;
  throws careful;
  static_assert(hs::is_same_v<decltype(hs::move(value)), int &&>);
  static_assert(hs::is_same_v<decltype(hs::forward<int &>(value)), int &>);
  static_assert(hs::is_same_v<decltype(hs::forward<int>(value)), int &&>);
  static_assert(hs::is_same_v<decltype(hs::as_const(value)), const int &>);
  static_assert(
      hs::is_same_v<decltype(hs::move_if_noexcept(careful)), const throws &>);
  static_assert(hs::is_same_v<decltype(hs::move_if_noexcept(value)), int &&>);
  static_assert(hs::is_same_v<decltype(hs::forward_like<const int &>(value)),
                              const int &>);
  static_cast<void>(careful);
  CHECK(hs::forward_like<int>(fixed) == 2);
  CHECK_EQ(hs::as_const(value), 1);
}

} // namespace

static_assert(hs::to_underlying(color::red) == 3);

// Numbers with and without a sign compare as numbers.
CONSTEXPR_TEST(utility, compares_as_numbers) {
  CHECK(hs::cmp_less(-1, 1U));
  CHECK(!hs::cmp_less(1U, -1));
  CHECK(hs::cmp_greater(1U, -1));
  CHECK(hs::cmp_equal(5, 5ULL));
  CHECK(hs::cmp_not_equal(-1, static_cast<unsigned>(-1)));
  CHECK(hs::cmp_less_equal(-1, 0U));
  CHECK(hs::cmp_greater_equal(0U, -1));
  CHECK(hs::in_range<unsigned char>(255));
  CHECK(!hs::in_range<unsigned char>(256));
  CHECK(!hs::in_range<unsigned>(-1));
  CHECK(hs::in_range<long long>(-1));
}
static_assert(
    hs::is_same_v<hs::make_index_sequence<3>, hs::index_sequence<0, 1, 2>>);
static_assert(hs::make_index_sequence<0>::size() == 0);
static_assert(
    hs::is_same_v<hs::index_sequence_for<int, char>, hs::index_sequence<0, 1>>);

CONSTEXPR_TEST(utility, passes_on_what_it_was_given) {
  int value = 1;
  hs::forward<int &>(value) = 2;
  CHECK_EQ(hs::forward<int>(value), 2);
  CHECK_EQ(hs::forward<int>(3), 3);
  CHECK(hs::addressof(value) == &value);
  CHECK_EQ(hs::move_if_noexcept(value), 2);
  CHECK_EQ(hs::to_underlying(color::red), 3);
  CHECK_EQ(hs::index_sequence<4, 5>::size(), 2U);
}
TEST(utility, knows_whether_it_is_a_constant) {
  constexpr bool in_a_constant = hs::is_constant_evaluated();
  static_assert(in_a_constant);
  const bool now = hs::is_constant_evaluated();
  // A compiler may work a constant variable out beforehand.
  static_cast<void>(now);
}

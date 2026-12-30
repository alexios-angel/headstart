// Making, reading and changing tuples.
#include "check.hpp"

#include <headstart/tuple.hpp>
#include <headstart/utility.hpp>

namespace hs = headstart;

namespace {
struct empty {};
struct last final {};
struct only_moves {
  int value;
  constexpr explicit only_moves(int v) : value(v) {}
  constexpr only_moves(only_moves &&other) noexcept : value(other.value) {
    other.value = 0;
  }
};

template <class T, class = void> constexpr bool has_order = false;
template <class T>
constexpr bool
    has_order<T, hs::void_t<decltype(hs::declval<T>() < hs::declval<T>())>> =
        true;
} // namespace

// A tuple has an order only if all of its parts have one.
static_assert(has_order<hs::tuple<>>);
static_assert(has_order<hs::tuple<int, char>>);
static_assert(!has_order<hs::tuple<int, empty>>);
static_assert(!has_order<hs::tuple<empty, int>>);

static_assert(sizeof(hs::tuple<int, empty>) == sizeof(int));
static_assert(sizeof(hs::tuple<int, last>) == sizeof(int));
static_assert(sizeof(hs::tuple<int, char, char>) == 2 * sizeof(int));
static_assert(__is_trivially_copyable(int) &&
              hs::tuple_size_v<const hs::tuple<int, char>> == 2);
static_assert(!hs::is_convertible_v<int, hs::tuple<only_moves>>);
static_assert(hs::is_constructible_v<hs::tuple<only_moves>, int>);
static_assert(!hs::is_constructible_v<hs::tuple<int>, hs::tuple<int, int>>);

CONSTEXPR_TEST(tuple, parts_have_numbers_and_names) {
  hs::tuple<int, char, long> t(1, 'x', 3L);
  hs::get<0>(t) = 7;
  auto &[a, b, c] = t;
  CHECK_EQ(a, 7);
  CHECK_EQ(b, 'x');
  c = 9;
  CHECK_EQ(hs::get<long>(t), 9);
}

CONSTEXPR_TEST(tuple, begins_with_zeros) {
  hs::tuple<int, void *, double> t;
  CHECK(t == hs::make_tuple(0, nullptr, 0.0));
}

CONSTEXPR_TEST(tuple, moves_parts_that_cannot_be_copied) {
  hs::tuple<only_moves, int> a(only_moves(5), 6);
  auto b = hs::move(a);
  CHECK_EQ(hs::get<0>(b).value, 5);
  CHECK_EQ(hs::get<0>(a).value, 0);
  auto c = hs::tuple_cat(hs::move(b), hs::tuple<char>('c'));
  CHECK_EQ(hs::get<0>(c).value, 5);
  CHECK_EQ(hs::get<2>(c), 'c');
}

CONSTEXPR_TEST(tuple, tie_assigns_to_variables) {
  int a = 0;
  long b = 0;
  hs::tie(a, hs::ignore, b) = hs::make_tuple(1, 2, 3);
  CHECK_EQ(a, 1);
  CHECK_EQ(b, 3);
  hs::tie(a, b) = hs::make_pair(4, 5);
  CHECK_EQ(a, 4);
  CHECK_EQ(b, 5);
}

CONSTEXPR_TEST(tuple, takes_other_tuples_and_pairs) {
  hs::tuple<long, long> t = hs::pair<int, char>(1, '\2');
  CHECK(t == hs::make_tuple(1, 2));
  t = hs::tuple<int, short>(3, short(4));
  CHECK(t == hs::make_tuple(3, 4));
  hs::tuple<long, long> u(5, 6);
  t.swap(u);
  CHECK(u == hs::make_tuple(3, 4));
}

CONSTEXPR_TEST(tuple, first_difference_decides) {
  CHECK(hs::make_tuple(1, 2, 3) < hs::make_tuple(1, 3, 0));
  CHECK(!(hs::make_tuple(1, 3, 0) < hs::make_tuple(1, 2, 3)));
  CHECK(!(hs::make_tuple(1, 2) < hs::make_tuple(1, 2)));
  CHECK(hs::make_tuple(1, 2) <= hs::make_tuple(1, 2));
  CHECK(hs::make_tuple(2, 1) > hs::make_tuple(1L, 2L));
  CHECK(hs::make_tuple(2, 1) != hs::make_tuple(1, 2));
  CHECK(hs::tuple<>() == hs::tuple<>());
}

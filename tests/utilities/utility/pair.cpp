#include "check.hpp"

#include <headstart/utility.hpp>

#include <utility>

namespace hs = headstart;

namespace {

struct only_moves {
  int value;
  constexpr explicit only_moves(int of) : value(of) {}
  constexpr only_moves(only_moves &&other) noexcept : value(other.value) {
    other.value = 0;
  }
  constexpr only_moves &operator=(only_moves &&other) noexcept {
    value = other.value;
    other.value = 0;
    return *this;
  }
};

CONSTEXPR_TEST(utility, pair_constructs) {
  hs::pair<int, char> empty;
  CHECK(empty.first == 0 && empty.second == 0);
  hs::pair<int, char> both(1, 'a');
  hs::pair<long, int> wider = both;
  CHECK(wider.first == 1 && wider.second == 'a');
  hs::pair<only_moves, int> moved(only_moves(3), 4);
  hs::pair<only_moves, int> target = hs::move(moved);
  CHECK(target.first.value == 3 && moved.first.value == 0);
  auto made = hs::make_pair(5, 'c');
  static_assert(hs::is_same_v<decltype(made), hs::pair<int, char>>);
  CHECK(hs::get<0>(made) == 5 && hs::get<char>(made) == 'c');
}

CONSTEXPR_TEST(utility, pair_assigns) {
  hs::pair<int, char> value(1, 'a');
  value = hs::pair<short, char>(short(7), 'b');
  CHECK(value.first == 7 && value.second == 'b');
  int number = 1;
  char letter = 'x';
  hs::pair<int &, char &> tied(number, letter);
  tied = value;
  CHECK(number == 7 && letter == 'b');
  hs::pair<int, char> other(9, 'z');
  value.swap(other);
  CHECK(value.first == 9 && other.second == 'b');
  swap(value, other);
  CHECK(value.first == 7);
}

template <class T, class = void> constexpr bool has_order = false;
template <class T>
constexpr bool
    has_order<T, hs::void_t<decltype(hs::declval<T>() < hs::declval<T>())>> =
        true;
// A pair has an order only if both parts have one.
static_assert(has_order<hs::pair<int, char>>);
static_assert(!has_order<hs::pair<int, only_moves>>);
static_assert(!has_order<hs::pair<only_moves, int>>);

CONSTEXPR_TEST(utility, pair_compares) {
  const hs::pair<int, int> small(1, 2);
  const hs::pair<int, int> large(1, 3);
  const hs::pair<long, long> same(1, 2);
  CHECK(small == small && small != large);
  CHECK(small < large && small <= large);
  CHECK(large > small && large >= small);
  CHECK(small == same);
}

CONSTEXPR_TEST(utility, pair_binds) {
  auto [first, second] = hs::make_pair(1, 'a');
  CHECK(first == 1 && second == 'a');
}

} // namespace

static_assert(hs::tuple_size_v<hs::pair<int, char>> == 2);
static_assert(hs::is_same_v<hs::tuple_element_t<1, hs::pair<int, char>>, char>);
static_assert(sizeof(hs::pair<int, char>) == sizeof(std::pair<int, char>));

// It lives beside the one of std.
CONSTEXPR_TEST(utility, beside_std) {
  CHECK_EQ(hs::make_pair(1, 2).first, std::make_pair(1, 2).first);
}

CONSTEXPR_TEST(utility, pair_gives_its_parts_as_what_it_is) {
  hs::pair<int, char> a(1, 'a');
  const hs::pair<int, char> b(2, 'b');
  CHECK_EQ(hs::get<int>(a), 1);
  CHECK_EQ(hs::get<char>(b), 'b');
  CHECK_EQ(hs::get<char>(hs::move(a)), 'a');
  CHECK_EQ(hs::get<char>(hs::move(b)), 'b');
  CHECK_EQ(hs::get<1>(hs::move(b)), 'b');
}

namespace {
/// Can't be copied as bytes, and has only `<`.
struct number {
  int value;
  constexpr explicit number(int of) : value(of) {}
  constexpr number(const number &other) : value(other.value) {}
  constexpr number &operator=(const number &other) {
    value = other.value;
    return *this;
  }
  friend constexpr bool operator<(const number &a, const number &b) {
    return a.value < b.value;
  }
};
} // namespace

CONSTEXPR_TEST(utility, pair_takes_parts_with_functions_of_their_own) {
  hs::pair<number, int> a(number(1), 2);
  const hs::pair<number, int> b(number(1), 3);
  CHECK(a < b && !(b < a));
  a = b;
  CHECK_EQ(a.second, 3);
}

// A constant pair of references is assigned to what they refer to.
CONSTEXPR_TEST(utility, constant_pair_of_references_is_assigned) {
  int numbers[] = {1, 2, 3, 4};
  const hs::pair<int &, int &> a(numbers[0], numbers[1]);
  const hs::pair<int &, int &> b(numbers[2], numbers[3]);
  a = b;
  CHECK(numbers[0] == 3 && numbers[1] == 4);
  numbers[2] = 5;
  a = hs::pair<int &, int &>(numbers[2], numbers[3]);
  CHECK_EQ(numbers[0], 5);
}

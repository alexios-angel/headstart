// Ends that aren't iterators, and what moves or swaps the elements behind
// iterators.
// needs: c++20
#include "../../algorithms/kinds.hpp"

#include <headstart/iterator.hpp>
#include <headstart/utility.hpp>

#include <iterator>
#include <type_traits>
#include <vector>

namespace hs = headstart;

namespace {
/// The end of a text: where its 0 is.
struct at_zero {
  friend constexpr bool operator==(const char *it, at_zero) {
    return *it == '\0';
  }
};
/// Has its own way to move and to swap the elements behind it.
struct own_ways {
  using value_type = int;
  using difference_type = int;
  int *place;
  int *swaps;
  constexpr int &operator*() const { return *place; }
  constexpr own_ways &operator++() {
    ++place;
    return *this;
  }
  constexpr own_ways operator++(int) {
    const own_ways old = *this;
    ++place;
    return old;
  }
  constexpr own_ways &operator--() {
    --place;
    return *this;
  }
  constexpr own_ways operator--(int) {
    const own_ways old = *this;
    --place;
    return old;
  }
  friend constexpr bool operator==(own_ways a, own_ways b) {
    return a.place == b.place;
  }
  friend constexpr int iter_move(const own_ways &it) { return *it + 100; }
  friend constexpr void iter_swap(const own_ways &a, const own_ways &b) {
    ++*a.swaps;
    hs::ranges::swap(*a, *b);
  }
};
static_assert(hs::bidirectional_iterator<own_ways>);
/// An element that isn't an object, but knows where its value is.
struct bit {
  unsigned *word;
  unsigned mask;
  constexpr bit(unsigned *in, int place) : word(in), mask(1U << place) {}
  constexpr bit(const bit &) = default;
  constexpr operator bool() const { return (*word & mask) != 0; }
  constexpr const bit &operator=(bool value) const {
    *word = value ? *word | mask : *word & ~mask;
    return *this;
  }
  constexpr bit &operator=(const bit &other) {
    static_cast<const bit &>(*this) = static_cast<bool>(other);
    return *this;
  }
};
struct bits {
  using value_type = bool;
  using difference_type = int;
  unsigned *word;
  int place = 0;
  constexpr bit operator*() const { return bit(word, place); }
  constexpr bits &operator++() {
    ++place;
    return *this;
  }
  constexpr bits operator++(int) { return bits{word, place++}; }
  bool operator==(const bits &) const = default;
};
} // namespace

CONSTEXPR_TEST(iterator, an_unreachable_end_is_never_there) {
  const char text[] = "ab";
  const char *it = text;
  CHECK(it != hs::unreachable_sentinel);
  CHECK(!(hs::unreachable_sentinel == it));
  while (it != hs::unreachable_sentinel && *it != 'b') {
    ++it;
  }
  CHECK(it == text + 1);
  static_assert(noexcept(it == hs::unreachable_sentinel));
}

CONSTEXPR_TEST(iterator, move_sentinel_ends_what_a_mover_goes_through) {
  int numbers[] = {1, 2, 3};
  const hs::move_iterator<int *> first(numbers);
  const hs::move_sentinel<const int *> last(numbers + 3);
  CHECK(first != last && last != first);
  CHECK(hs::next(first, 3) == last);
  CHECK_EQ(last - first, 3);
  CHECK_EQ(first - last, -3);
  hs::move_sentinel<const int *> other = hs::move_sentinel<int *>(numbers);
  CHECK(first == other);
  other = hs::move_sentinel<int *>(numbers + 1);
  CHECK(other.base() == numbers + 1);

  const char text[] = "ab";
  hs::move_iterator<const char *> letter(text);
  const hs::move_sentinel<at_zero> end;
  CHECK(letter != end);
  letter += 2;
  CHECK(letter == end);
}

CONSTEXPR_TEST(iterator, iter_move_gives_what_can_be_taken) {
  int number = 3;
  static_assert(
      std::is_same_v<decltype(hs::ranges::iter_move(&number)), int &&>);
  CHECK_EQ(hs::ranges::iter_move(&number), 3);
  CHECK_EQ(hs::ranges::iter_move(hs::make_move_iterator(&number)), 3);
  unsigned word = 2;
  bits it{&word};
  static_assert(std::is_same_v<decltype(hs::ranges::iter_move(it)), bit>);
  CHECK(!hs::ranges::iter_move(it));
  CHECK(hs::ranges::iter_move(++it));

  int swaps = 0;
  own_ways own{&number, &swaps};
  CHECK_EQ(hs::ranges::iter_move(own), 103);
  CHECK_EQ(*hs::move_iterator<own_ways>(own), 103);
  CHECK_EQ(hs::ranges::iter_move(hs::reverse_iterator<own_ways>(++own)), 103);
}

CONSTEXPR_TEST(iterator, iter_swap_exchanges_elements_of_any_kind) {
  int a[] = {1, 2};
  hs::ranges::iter_swap(a + 0, a + 1);
  CHECK(kinds::holds(a, {2, 1}));

  // Nothing but moves can exchange these.
  char b[] = {1, 2};
  signed char c[] = {7, 8};
  hs::ranges::iter_swap(b + 0, c + 1);
  CHECK(kinds::holds(b, {8, 2}));
  CHECK(kinds::holds(c, {7, 1}));
  unsigned word = 1;
  hs::ranges::iter_swap(bits{&word}, bits{&word, 3});
  CHECK_EQ(word, 8U);
}

CONSTEXPR_TEST(iterator, iter_swap_asks_the_iterator_first) {
  int a[] = {1, 2};
  int swaps = 0;
  const own_ways first{a, &swaps};
  const own_ways second{a + 1, &swaps};
  CHECK(first != second);
  hs::ranges::iter_swap(first, second);
  CHECK_EQ(swaps, 1);
  hs::ranges::iter_swap(hs::move_iterator<own_ways>(first),
                        hs::move_iterator<own_ways>(second));
  CHECK_EQ(swaps, 2);
  hs::ranges::iter_swap(
      hs::reverse_iterator<own_ways>(second),
      hs::reverse_iterator<own_ways>(own_ways{a + 2, &swaps}));
  CHECK_EQ(swaps, 3);
  CHECK(kinds::holds(a, {2, 1}));
}

static_assert(hs::sentinel_for<at_zero, const char *>);
static_assert(!hs::sized_sentinel_for<at_zero, const char *>);
static_assert(hs::sentinel_for<hs::move_sentinel<at_zero>,
                               hs::move_iterator<const char *>>);
static_assert(
    hs::sized_sentinel_for<hs::move_sentinel<int *>, hs::move_iterator<int *>>);
static_assert(!hs::sized_sentinel_for<hs::move_sentinel<at_zero>,
                                      hs::move_iterator<const char *>>);
static_assert(std::is_empty_v<hs::default_sentinel_t>);
static_assert(noexcept(hs::ranges::iter_swap(static_cast<int *>(nullptr),
                                             static_cast<int *>(nullptr))));
static_assert(!noexcept(hs::ranges::iter_swap(own_ways(), own_ways())));

// copy, copy_n, copy_backward, move and move_backward.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/type_traits.hpp>

#include <algorithm>
#include <iterator>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace hs = headstart;
using kinds::careful;
using kinds::level;
using kinds::place;

namespace {
/// Copies the first numbers of a row in each way that goes forward.
template <class In, class Out> constexpr void check_forward(In in, Out out) {
  const int from[] = {1, 2, 3};
  for (int count = 0; count <= 3; ++count) {
    int to[] = {0, 0, 0, 0, 0};
    const auto end = hs::copy(in(from), in(from + count), out(to + 1));
    CHECK(place(end) == to + 1 + count);
    for (int i = 0; i < 5; ++i) {
      CHECK_EQ(to[i], i >= 1 && i <= count ? i : 0);
    }
    int moved[] = {0, 0, 0, 0, 0};
    const auto behind = hs::move(in(from), in(from + count), out(moved));
    CHECK(place(behind) == moved + count);
    CHECK(hs::equal(moved, moved + 4, to + 1));
    int counted[] = {0, 0, 0, 0, 0};
    const auto last = hs::copy_n(in(from), count, out(counted));
    CHECK(place(last) == counted + count);
    CHECK(hs::equal(counted, counted + 4, to + 1));
  }
}
template <class In, class Out> constexpr void check_backward(In in, Out out) {
  const int from[] = {1, 2, 3};
  for (int count = 0; count <= 3; ++count) {
    int to[] = {0, 0, 0, 0, 0};
    const auto begin =
        hs::copy_backward(in(from), in(from + count), out(to + 4));
    CHECK(place(begin) == to + 4 - count);
    for (int i = 0; i < 5; ++i) {
      CHECK_EQ(to[i], i >= 4 - count && i < 4 ? i + count - 3 : 0);
    }
    int moved[] = {0, 0, 0, 0, 0};
    const auto first =
        hs::move_backward(in(from), in(from + count), out(moved + 4));
    CHECK(place(first) == moved + 4 - count);
    CHECK(hs::equal(moved, moved + 5, to));
  }
}
} // namespace

CONSTEXPR_TEST(algorithm, copies_with_all_kinds) {
  kinds::each<level::input>([](auto in) {
    kinds::each<level::input>([&in](auto out) { check_forward(in, out); });
  });
}

CONSTEXPR_TEST(algorithm, copies_backward_with_all_kinds) {
  kinds::each<level::bidirectional>([](auto in) {
    kinds::each<level::bidirectional>(
        [&in](auto out) { check_backward(in, out); });
  });
}

CONSTEXPR_TEST(algorithm, copies_to_a_place_that_overlaps) {
  int row[100] = {};
  for (int i = 0; i < 100; ++i) {
    row[i] = i;
  }
  CHECK(hs::copy(row + 3, row + 100, row) == row + 97);
  for (int i = 0; i < 100; ++i) {
    CHECK_EQ(row[i], i < 97 ? i + 3 : i);
  }
  CHECK(hs::copy_backward(row, row + 97, row + 98) == row + 1);
  for (int i = 0; i < 98; ++i) {
    CHECK_EQ(row[i], i < 1 ? 3 : i + 2);
  }
  CHECK(hs::move(row + 1, row + 98, row) == row + 97);
  CHECK(hs::move_backward(row, row + 97, row + 100) == row + 3);
  for (int i = 3; i < 100; ++i) {
    CHECK_EQ(row[i], i);
  }
  CHECK(hs::copy(row, row + 100, row) == row + 100); // To where they are.
  CHECK_EQ(row[50], 50);
}

CONSTEXPR_TEST(algorithm, copies_nothing_from_nowhere) {
  int *const nowhere = nullptr;
  int one = 1;
  CHECK(hs::copy(nowhere, nowhere, &one) == &one);
  CHECK(hs::copy(&one, &one, nowhere) == nullptr);
  CHECK(hs::copy_backward(nowhere, nowhere, nowhere) == nullptr);
  CHECK(hs::move(nowhere, nowhere, nowhere) == nullptr);
  CHECK(hs::move_backward(nowhere, nowhere, nowhere) == nullptr);
  CHECK(hs::copy_n(nowhere, 0, nowhere) == nullptr);
  CHECK(hs::copy_n(&one, -1, nowhere) == nullptr);
}

CONSTEXPR_TEST(algorithm, counts_with_all_that_turns_into_a_number) {
  const int from[] = {1, 2, 3};
  int to[3] = {};
  CHECK(hs::copy_n(from, kinds::amount{2}, to) == to + 2);
  CHECK(kinds::holds(to, {1, 2, 0}));
  CHECK(hs::copy_n(from, 3U, to) == to + 3);
  CHECK(hs::copy_n(from, true, to + 1) == to + 2);
  CHECK(kinds::holds(to, {1, 1, 3}));
  CHECK(hs::copy_n(from, static_cast<signed char>(-5), to) == to);
}

CONSTEXPR_TEST(algorithm, assigns_what_no_block_can) {
  // Another type, and a type with an assignment of its own.
  const int numbers[] = {1, -2, 3};
  long long wide[3] = {};
  hs::copy(numbers, numbers + 3, wide);
  CHECK(kinds::holds(wide, {1LL, -2LL, 3LL}));
  careful from[] = {1, 2, 3};
  careful to[3];
  hs::copy(from, from + 3, to);
  CHECK(kinds::holds(to, {careful(1), careful(2), careful(3)}));
  CHECK(!from[0].is_moved);
  hs::move(from, from + 2, to + 1);
  CHECK(kinds::holds(to, {careful(1), careful(1), careful(2)}));
  CHECK(from[0].is_moved && from[1].is_moved && !from[2].is_moved);
  hs::move_backward(to, to + 2, to + 3);
  CHECK(to[2] == careful(1) && to[1] == careful(1) && to[0].is_moved);
}

namespace {
/// Its last bytes are free, and `rest` of the type below is in them.
struct base {
  constexpr base(int a_number, char a_letter)
      : number(a_number), letter(a_letter) {}
  int number;
  char letter;
};
struct derived : base {
  constexpr derived(int a_number, char a_letter, char a_rest)
      : base(a_number, a_letter), rest(a_rest) {}
  char rest;
};
constexpr base *base_of(derived &whole) { return &whole; }

/// All of its functions are those of the compiler but one, which takes what
/// isn't const.
struct picky {
  int value;
  constexpr picky(int number) : value(number) {}
  picky(const picky &) = default;
  picky &operator=(const picky &) = default;
  template <class T> constexpr picky &operator=(T &&other) {
    value = other.value + 100;
    return *this;
  }
};
} // namespace

CONSTEXPR_TEST(algorithm, copies_a_base_without_what_follows) {
  derived from(1, 'a', 'x');
  derived to(2, 'b', 'y');
  hs::copy(base_of(from), base_of(from) + 1, base_of(to));
  CHECK(to.number == 1 && to.letter == 'a' && to.rest == 'y');
}
// Visual Studio can't step back from the end of a base in a constant, see
// docs/not-constexpr.md.
#if HEADSTART_MSVC
TEST(algorithm, moves_a_base_back_without_what_follows) {
#else
CONSTEXPR_TEST(algorithm, moves_a_base_back_without_what_follows) {
#endif
  derived from(1, 'a', 'x');
  derived to(2, 'b', 'y');
  hs::move_backward(base_of(from), base_of(from) + 1, base_of(to) + 1);
  CHECK(to.number == 1 && to.letter == 'a' && to.rest == 'y');
}

CONSTEXPR_TEST(algorithm, chooses_the_assignment_that_fits) {
  picky from[2] = {1, 2};
  picky to[2] = {0, 0};
  hs::copy(from, from + 2, to);
  CHECK(to[0].value == 101 && to[1].value == 102);
  const picky *const fixed = from;
  hs::copy(fixed, fixed + 2, to);
  CHECK(to[0].value == 1 && to[1].value == 2);
}

// Each volatile element has to be read or written by itself. At run time only,
// as a constant can't read one.
static_assert(!hs::detail::copies_block<volatile int *, int *>);
static_assert(!hs::detail::copies_block<int *, volatile int *>);
TEST(algorithm, copies_volatile_elements_one_by_one) {
  volatile int from[] = {1, 2, 3};
  int to[3] = {};
  CHECK(hs::copy(from, from + 3, to) == to + 3);
  CHECK(kinds::holds(to, {1, 2, 3}));
  CHECK(hs::copy(to, to + 2, from + 1) == from + 3);
  CHECK(from[0] == 1 && from[1] == 1 && from[2] == 2);
}

// At run time only: they need memory, or a stream.
TEST(algorithm, copies_with_iterators_of_std) {
  const std::vector<int> from = {1, 2, 3};
  std::vector<int> to;
  hs::copy(from.begin(), from.end(), std::back_inserter(to));
  CHECK(to == from);
  std::vector<std::unique_ptr<int>> pointers(2);
  pointers[0] = std::make_unique<int>(7);
  std::vector<std::unique_ptr<int>> others(2);
  hs::move(pointers.begin(), pointers.end(), others.begin());
  CHECK(pointers[0] == nullptr);
  CHECK_EQ(*others[0], 7);
}
TEST(algorithm, reads_no_more_than_it_needs) {
  std::istringstream text("1 2 3 4");
  int two[2] = {};
  hs::copy_n(std::istream_iterator<int>(text), 2, two);
  CHECK(kinds::holds(two, {1, 2}));
  int next = 0;
  text >> next;
  CHECK_EQ(next, 3);
}

// Every size and distance, compared with what std does.
TEST(algorithm, copies_as_std_does) {
  std::vector<unsigned char> ours(300);
  for (hs::size_t i = 0; i < ours.size(); ++i) {
    ours[i] = static_cast<unsigned char>(i);
  }
  std::vector<unsigned char> theirs = ours;
  for (int count = 0; count < 200; ++count) {
    for (int shift = 0; shift < 40; shift += 7) {
      hs::copy(&ours[40], &ours[40] + count, &ours[40 - shift]);
      std::copy(&theirs[40], &theirs[40] + count, &theirs[40 - shift]);
      hs::copy_backward(&ours[0], &ours[0] + count, &ours[shift] + count);
      std::copy_backward(&theirs[0], &theirs[0] + count,
                         &theirs[shift] + count);
      CHECK(ours == theirs);
    }
  }
}

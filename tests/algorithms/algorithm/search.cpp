// search, find_end, search_n and find_first_of.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>

namespace hs = headstart;
using kinds::level;
using kinds::place;

namespace {
constexpr auto is_same_half = [](long a, long b) {
  return kinds::answer{a / 2 == b / 2};
};
/// Digit `at` of a number with this base.
constexpr int digit(int number, int at, int base) {
  for (; at > 0; --at) {
    number /= base;
  }
  return number % base;
}
/// The last eight binary digits of a number.
struct bits {
  int of[8] = {};
  constexpr explicit bits(int number) {
    for (int i = 0; i < 8; ++i) {
      of[i] = digit(number, i, 2);
    }
  }
};
/// Whether a word begins at a place of a row.
constexpr bool begins_at(const int *row, const int *word, int length) {
  for (int i = 0; i < length; ++i) {
    if (row[i] != word[i]) {
      return false;
    }
  }
  return true;
}
/// Searches for a word in a row of six, and compares with every place.
template <class Make>
constexpr void search_word(Make it, const int *row, const int *word,
                           int length) {
  int first = 6;
  int last = 6;
  for (int i = 0; i + length <= 6; ++i) {
    if (begins_at(row + i, word, length)) {
      first = first == 6 ? i : first;
      last = i;
    }
  }
  last = length == 0 ? 6 : last;
  CHECK(place(hs::search(it(row), it(row + 6), it(word), it(word + length))) ==
        row + first);
  CHECK(place(hs::find_end(it(row), it(row + 6), it(word),
                           it(word + length))) == row + last);
}
} // namespace

CONSTEXPR_TEST(algorithm, finds_words) {
  kinds::each<level::forward>([](auto it) {
    // Rows and words with 0 and 1. No word is as long as the one before it.
    for (int number = 0; number < 192; number += 5) {
      const bits row(number);
      const bits word(number / 7);
      search_word(it, row.of, word.of, number % 4);
    }
  });
}
CONSTEXPR_TEST(algorithm, finds_words_with_a_test) {
  kinds::each<level::forward>([](auto it) {
    const int row[] = {4, 2, 5, 8, 3, 4};
    const long word[] = {3, 4};
    const auto find = [&](int from, int to) {
      return place(hs::search(it(row + from), it(row + to), it(word + 0),
                              it(word + 2), is_same_half)) -
             row;
    };
    CHECK_EQ(find(0, 6), 1);
    CHECK_EQ(find(2, 6), 4);
    CHECK_EQ(find(2, 5), 5);
    CHECK_EQ(find(5, 6), 6);
    CHECK_EQ(find(6, 6), 6);
    CHECK(place(hs::find_end(it(row + 0), it(row + 6), it(word + 0),
                             it(word + 2), is_same_half)) == row + 4);
    CHECK(place(hs::find_end(it(row + 0), it(row + 5), it(word + 0),
                             it(word + 2), is_same_half)) == row + 1);
    CHECK(place(hs::find_end(it(row + 0), it(row + 1), it(word + 0),
                             it(word + 2), is_same_half)) == row + 1);
    CHECK(place(hs::find_end(it(row + 0), it(row + 0), it(word + 0),
                             it(word + 2), is_same_half)) == row);
  });
}

namespace {
struct finds_second {
  template <class It> struct result {
    It first;
    It second;
  };
  template <class It> constexpr result<It> operator()(It first, It last) const {
    return {++first, last};
  }
};
} // namespace

CONSTEXPR_TEST(algorithm, asks_a_searcher) {
  const int row[] = {4, 2, 5};
  CHECK(hs::search(row, row + 3, finds_second()) == row + 1);
}

namespace {
/// Searches for several equal ones in a row, and counts the questions.
template <class Make>
constexpr void search_many(Make it, const int *row, int size, int count) {
  int expected = size;
  int in_a_row = 0;
  for (int i = 0; i < size && expected == size; ++i) {
    in_a_row = row[i] == 1 ? in_a_row + 1 : 0;
    expected = in_a_row == count ? i + 1 - count : expected;
  }
  expected = count <= 0 ? 0 : expected;
  int asked = 0;
  const auto is_same = [&asked](int a, int b) {
    ++asked;
    return kinds::answer{a == b};
  };
  CHECK(place(hs::search_n(it(row), it(row + size), kinds::amount{count}, 1,
                           is_same)) == row + expected);
  CHECK(asked <= size);
  CHECK(place(hs::search_n(it(row), it(row + size), count, 1L)) ==
        row + expected);
}
} // namespace

CONSTEXPR_TEST(algorithm, finds_many_in_a_row) {
  kinds::each<level::forward>([](auto it) {
    for (int number = 0; number < 1536; number += 7) {
      search_many(it, bits(number / 6).of, 8, (number % 6) - 1);
    }
    const int none = 1;
    search_many(it, &none, 0, 1);
    search_many(it, &none, 1, 2);
    search_many(it, &none, 1, 1);
  });
}
CONSTEXPR_TEST(algorithm, finds_one_of_several) {
  kinds::each<level::input>([](auto it) {
    const int row[] = {4, 7, 2, 5};
    const long wanted[] = {5, 2};
    const auto find = [&](int to, int many) {
      return place(hs::find_first_of(it(row + 0), it(row + to), wanted,
                                     wanted + many)) -
             row;
    };
    CHECK_EQ(find(4, 2), 2);
    CHECK_EQ(find(4, 1), 3);
    CHECK_EQ(find(2, 2), 2);
    CHECK_EQ(find(4, 0), 4);
    CHECK_EQ(find(0, 2), 0);
    CHECK(place(hs::find_first_of(it(row + 0), it(row + 4), wanted, wanted + 2,
                                  is_same_half)) == row + 0);
  });
}

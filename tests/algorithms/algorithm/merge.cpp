// merge and inplace_merge.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>

#include <algorithm>
#include <list>
#include <memory>
#include <string>
#include <vector>

namespace hs = headstart;
using kinds::level;

namespace {
/// An element whose place in the beginning can be seen.
struct card {
  int key;
  int place;
  friend constexpr bool operator==(const card &a, const card &b) {
    return a.key == b.key && a.place == b.place;
  }
};
struct by_key {
  constexpr kinds::answer operator()(const card &a, const card &b) const {
    return {a.key < b.key};
  }
};
/// Whether cards are in order, and equal ones in the order of their places.
constexpr bool is_stable(const card *row, int size) {
  for (int i = 1; i < size; ++i) {
    const card &a = row[i - 1];
    const card &b = row[i];
    if (b.key < a.key || (a.key == b.key && b.place < a.place)) {
      return false;
    }
  }
  return true;
}
/// Two rows of cards in order, one behind the other. Their keys rise by 0, 1 or
/// 2 in each step.
constexpr void deal(card *row, int left, int right, kinds::dice &dice) {
  for (int i = 0, key = 0; i < left + right; ++i) {
    key = i == left ? dice.below(4) : key + dice.below(3);
    row[i] = {key, i};
  }
}

template <class In, class Other, class Out>
constexpr void merge_cards(In in, Other other, Out out) {
  kinds::dice dice;
  for (int left = 0; left <= 3; ++left) {
    for (int right = 0; right <= 3; ++right) {
      card row[7] = {};
      card merged[7] = {};
      deal(row, left, right, dice);
      const auto end =
          hs::merge(in(row + 0), in(row + left), other(row + left),
                    other(row + left + right), out(merged + 0), by_key());
      CHECK(kinds::place(end) == merged + left + right);
      CHECK(is_stable(merged, left + right));
      CHECK(kinds::has_all_of(row, merged, 7));
      CHECK(merged[6] == card());
    }
  }
}
} // namespace

CONSTEXPR_TEST(algorithm, merges_with_all_kinds) {
  kinds::each<level::input>([](auto in) {
    merge_cards(in, kinds::pointer_maker(), kinds::pointer_maker());
    merge_cards(kinds::pointer_maker(), in, kinds::pointer_maker());
    merge_cards(kinds::pointer_maker(), kinds::pointer_maker(), in);
  });
}
CONSTEXPR_TEST(algorithm, merges_without_a_comparison) {
  const int odd[] = {1, 3, 5, 7, 9};
  const long even[] = {0, 2, 4};
  long merged[8] = {};
  CHECK(hs::merge(odd, odd + 5, even, even + 3, merged) == merged + 8);
  CHECK(kinds::holds(merged, {0, 1, 2, 3, 4, 5, 7, 9}));
  hs::inplace_merge(merged, merged, merged + 8);
  long parts[] = {2, 4, 9, 1, 4, 5};
  hs::inplace_merge(parts, parts + 3, parts + 6);
  CHECK(kinds::holds(parts, {1, 2, 4, 4, 5, 9}));
}

namespace {
/// Merges two parts of a row with all kinds of iterators.
template <class Make>
constexpr void merge_in_place(Make it, int left, int right, kinds::dice &dice) {
  card row[82] = {};
  deal(row + 1, left, right, dice);
  const int size = left + right;
  row[0] = {-7, -7};
  row[size + 1] = row[0];
  int asked = 0;
  hs::inplace_merge(it(row + 1), it(row + 1 + left), it(row + 1 + size),
                    [&asked](const card &a, const card &b) {
                      ++asked;
                      return a.key < b.key;
                    });
  CHECK(is_stable(row + 1, size));
  int places = 0;
  for (int i = 1; i <= size; ++i) {
    places += row[i].place;
  }
  CHECK_EQ(places, size * (size - 1) / 2);
  CHECK((row[0] == card{-7, -7}) && (row[size + 1] == card{-7, -7}));
  if (!hs::detail::lacks_memory<card>()) {
    CHECK(asked < size || size == 0);
  }
}
/// Merges parts of every size, up to this one.
template <class Make> constexpr void merge_all_sizes(Make it, int most) {
  kinds::dice dice;
  for (int left = 0; left <= most; ++left) {
    for (int right = 0; right <= most; ++right) {
      merge_in_place(it, left, right, dice);
    }
  }
}
} // namespace

CONSTEXPR_TEST(algorithm, merges_in_place_with_all_kinds) {
  kinds::each<level::bidirectional>([](auto it) { merge_all_sizes(it, 5); });
}
TEST(algorithm, merges_every_size_in_place) { // Too many steps for a constant.
  merge_all_sizes(kinds::pointer_maker(), 40);
  merge_all_sizes(kinds::maker<hs::bidirectional_iterator_tag>(), 40);
}
CONSTEXPR_TEST(algorithm, merges_with_any_room) {
  // A system may have no memory left, or only a little.
  kinds::dice dice;
  for (int size = 2; size <= 12; ++size) {
    for (int left = 1; left < size; ++left) {
      card row[12] = {};
      deal(row, left, size - left, dice);
      by_key less;
      hs::detail::merge_parts<card *>(
          {row, row + left, row + size, left, size - left}, {nullptr, 0}, less);
      CHECK(is_stable(row, size));
    }
  }
}
TEST(algorithm, merges_with_little_room) { // Only C++20 has it in a constant.
  kinds::dice dice;
  for (int room = 0; room <= 9; ++room) {
    const hs::detail::scratch<card> memory(static_cast<hs::size_t>(room));
    for (int left = 1; left < 40; ++left) {
      card row[40] = {};
      deal(row, left, 40 - left, dice);
      by_key less;
      hs::detail::merge_parts<card *>(
          {row, row + left, row + 40, left, 40 - left}, memory.room(), less);
      CHECK(is_stable(row, 40));
    }
  }
}
CONSTEXPR_20_TEST(algorithm, has_no_room_for_more_than_a_number_can_say) {
  // Their bytes would be as many as those of one element, modulo 2^64 or 2^32.
  constexpr auto many = static_cast<hs::size_t>(-1) / sizeof(card) + 2;
  CHECK_EQ(hs::detail::scratch<card>(many).room().count, 0U);
  CHECK_EQ(hs::detail::scratch<card>(3).room().count, 3U);
}

namespace {
std::vector<int> sorted_numbers(int size, kinds::dice &dice) {
  std::vector<int> made;
  for (int i = 0; i < size; ++i) {
    made.push_back(dice.below(1000));
  }
  std::sort(made.begin(), made.end());
  return made;
}
} // namespace

TEST(algorithm, merges_like_std) { // Not in a constant, where std can't.
  kinds::dice dice;
  for (const int left : {0, 1, 5, 100, 999}) {
    for (const int right : {0, 1, 7, 12, 100, 120, 1000}) {
      std::vector<int> a = sorted_numbers(left, dice);
      const std::vector<int> b = sorted_numbers(right, dice);
      std::vector<int> mine(a.size() + b.size());
      std::vector<int> other(a.size() + b.size());
      hs::merge(a.begin(), a.end(), b.begin(), b.end(), mine.begin());
      std::merge(a.begin(), a.end(), b.begin(), b.end(), other.begin());
      CHECK(mine == other);
      a.insert(a.end(), b.begin(), b.end());
      int asked = 0;
      hs::inplace_merge(a.begin(), a.begin() + left, a.end(),
                        [&asked](int x, int y) { return ++asked, x < y; });
      CHECK(a == other);
      CHECK(asked < left + right || asked == 0);
    }
  }
}
TEST(algorithm, merges_elements_that_only_move) { // unique_ptr and list of std.
  std::list<std::unique_ptr<int>> row;
  for (const int i : {1, 3, 5, 7, 9, 0, 2, 4, 6, 8, 10, 12}) {
    row.push_back(std::make_unique<int>(i));
  }
  hs::inplace_merge(row.begin(), std::next(row.begin(), 5), row.end(),
                    [](const auto &a, const auto &b) { return *a < *b; });
  int last = -1;
  for (const auto &element : row) {
    CHECK(element != nullptr && last < *element);
    last = *element;
  }
}

#if HEADSTART_EXCEPTIONS
namespace {
/// Counts how many of them there are.
struct counted {
  static inline int living = 0;
  int value;
  explicit counted(int number) : value(number) { ++living; }
  counted(const counted &other) : value(other.value) { ++living; }
  counted &operator=(const counted &) = default;
  ~counted() { --living; }
};
/// Compares them, but only so many times.
struct tired_less {
  int chances;
  bool operator()(const counted &a, const counted &b) {
    if (chances-- == 0) {
      throw a.value;
    }
    return a.value < b.value;
  }
};
void merge_until_tired(int left, int chances) {
  std::vector<counted> row;
  for (int i = 0; i < 12; ++i) {
    row.emplace_back(i < left ? i * 2 : (i - left) * 3);
  }
  try {
    hs::inplace_merge(row.begin(), row.begin() + left, row.end(),
                      tired_less{chances});
    CHECK(chances >= 4); // Each element of the smaller part needs one.
  } catch (int) {
    CHECK(chances < 11);
  }
  CHECK_EQ(counted::living, 12);
}
} // namespace

TEST(algorithm, ends_what_it_put_aside) { // No constant catches anything.
  for (int chances = 0; chances < 20; ++chances) {
    merge_until_tired(4, chances);
    merge_until_tired(8, chances);
  }
  CHECK_EQ(counted::living, 0);
}
#endif

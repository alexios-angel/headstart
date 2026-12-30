// is_partitioned, partition_point, partition, partition_copy and
// stable_partition.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>

#include <list>
#include <memory>
#include <string>
#include <vector>

namespace hs = headstart;
using kinds::careful;
using kinds::level;
using kinds::place;

namespace {
/// Bit i of `choice` says whether i passes. Counts the questions.
struct chosen {
  unsigned choice;
  int *asked;
  constexpr kinds::answer operator()(const careful &x) const {
    ++*asked;
    return {(choice >> x.value & 1U) != 0};
  }
};
/// Six numbers in order, and what is around them.
struct six {
  careful row[8] = {{-1}, {0}, {1}, {2}, {3}, {4}, {5}, {-2}};
  careful *first = row + 1;
  careful *last = row + 7;
  constexpr bool is_whole() const {
    int seen = 0;
    for (int i = 1; i < 7; ++i) {
      seen += row[i].is_moved ? 0 : 1 << row[i].value;
    }
    return seen == 63 && row[0] == careful(-1) && row[7] == careful(-2);
  }
};
constexpr int count_bits(unsigned choice) {
  int ones = 0;
  for (; choice != 0; choice >>= 1U) {
    ones += static_cast<int>(choice & 1U);
  }
  return ones;
}
/// Whether the numbers from `first` to `last` pass, or don't, and rise.
constexpr bool is_side(const careful *first, const careful *last,
                       unsigned choice, bool passes, bool rises) {
  for (const careful *it = first; it != last; ++it) {
    if (((choice >> it->value & 1U) != 0) != passes) {
      return false;
    }
    if (rises && it != first && it->value < it[-1].value) {
      return false;
    }
  }
  return true;
}

template <class Make> constexpr void check_split(Make it, unsigned choice) {
  six numbers;
  int asked = 0;
  careful *border = place(hs::partition(it(numbers.first), it(numbers.last),
                                        chosen{choice, &asked}));
  CHECK_EQ(asked, 6);
  CHECK(numbers.is_whole());
  CHECK_EQ(border - numbers.first, count_bits(choice));
  CHECK(is_side(numbers.first, border, choice, true, false));
  CHECK(is_side(border, numbers.last, choice, false, false));
  CHECK(hs::is_partitioned(it(numbers.first), it(numbers.last),
                           chosen{choice, &asked}));
  CHECK_EQ(asked, 12);
  CHECK(place(hs::partition_point(it(numbers.first), it(numbers.last),
                                  chosen{choice, &asked})) == border);
  CHECK(asked <= 12 + 4);
}
template <class Make>
constexpr void check_stable_split(Make it, unsigned choice) {
  six numbers;
  int asked = 0;
  careful *const border = place(hs::stable_partition(
      it(numbers.first), it(numbers.last), chosen{choice, &asked}));
  CHECK_EQ(asked, 6);
  CHECK(numbers.is_whole());
  CHECK_EQ(border - numbers.first, count_bits(choice));
  CHECK(is_side(numbers.first, border, choice, true, true));
  CHECK(is_side(border, numbers.last, choice, false, true));
}
/// Splits six numbers with room for a few.
constexpr void split_with_room(unsigned choice,
                               hs::detail::room_for<careful> room) {
  // The first number is known not to pass.
  choice &= ~1U;
  six numbers;
  int asked = 0;
  chosen passes{choice, &asked};
  careful *const border = hs::detail::split_stably(
      numbers.first, numbers.last, hs::ptrdiff_t{6}, room, passes);
  CHECK_EQ(asked, 5);
  CHECK(numbers.is_whole());
  CHECK(is_side(numbers.first, border, choice, true, true));
  CHECK(is_side(border, numbers.last, choice, false, true));
}
} // namespace

CONSTEXPR_TEST(algorithm, splits_with_all_kinds) {
  kinds::each<level::forward>([](auto it) {
    for (unsigned choice = 0; choice < 64; choice += 3) {
      check_split(it, choice);
    }
    six numbers;
    int asked = 0;
    CHECK(place(hs::partition(it(numbers.first), it(numbers.first),
                              chosen{1, &asked})) == numbers.first);
    CHECK(hs::is_partitioned(it(numbers.first), it(numbers.first),
                             chosen{1, &asked}));
    CHECK_EQ(asked, 0);
    // The second number doesn't pass, but the third one does.
    CHECK(!hs::is_partitioned(it(numbers.first), it(numbers.last),
                              chosen{5, &asked}));
    CHECK_EQ(asked, 3);
  });
}
CONSTEXPR_TEST(algorithm, splits_stably_with_all_kinds) {
  kinds::each<level::bidirectional>([](auto it) {
    for (unsigned choice = 0; choice < 64; choice += 3) {
      check_stable_split(it, choice);
    }
    six numbers;
    int asked = 0;
    CHECK(place(hs::stable_partition(it(numbers.first), it(numbers.first),
                                     chosen{1, &asked})) == numbers.first);
  });
}
CONSTEXPR_TEST(algorithm, splits_without_room) {
  for (unsigned choice = 0; choice < 64; choice += 2) {
    split_with_room(choice, {nullptr, 0});
  }
}
TEST(algorithm, splits_with_little_room) { // Only C++20 has it in a constant.
  for (hs::size_t count = 1; count <= 6; ++count) {
    const hs::detail::scratch<careful> memory(count);
    for (unsigned choice = 0; choice < 64; choice += 2) {
      split_with_room(choice, memory.room());
    }
  }
}
CONSTEXPR_TEST(algorithm, splits_numbers) {
  int row[] = {3, 8, 1, 6, 4, 7, 2, 5};
  const auto is_small = [](int x) { return x < 5; };
  CHECK(hs::partition(row, row + 8, is_small) == row + 4);
  CHECK(row[0] + row[1] + row[2] + row[3] == 10);
  CHECK(hs::partition(row, row, is_small) == row);
  int other[] = {3, 8, 1, 6, 4, 7, 2, 5};
  CHECK(hs::stable_partition(other, other + 8, is_small) == other + 4);
  CHECK(kinds::holds(other, {3, 1, 4, 2, 8, 6, 7, 5}));
}

namespace {
/// Splits numbers below 100 around one of them, and counts them.
void split_around(int border, int size, kinds::dice &dice) {
  std::vector<short> row;
  int counts[100] = {};
  int expected = 0;
  for (int i = 0; i < size; ++i) {
    row.push_back(static_cast<short>(dice.below(100)));
    ++counts[row.back()];
    expected += row.back() < border ? 1 : 0;
  }
  int asked = 0;
  const auto is_low = [border, &asked](short x) {
    ++asked;
    return x < border;
  };
  const auto found = hs::partition(row.begin(), row.end(), is_low);
  CHECK_EQ(asked, size);
  CHECK_EQ(found - row.begin(), expected);
  CHECK(hs::is_partitioned(row.begin(), row.end(), is_low));
  for (const short x : row) {
    --counts[x];
  }
  CHECK(hs::count(counts, counts + 100, 0) == 100);
}
} // namespace

// Many numbers are looked at in blocks of 64, but only at run time.
TEST(algorithm, splits_many_numbers) {
  kinds::dice dice;
  for (const int border : {0, 1, 20, 50, 80, 99, 100}) {
    for (int size = 120; size < 420; ++size) {
      split_around(border, size, dice);
    }
  }
}
CONSTEXPR_TEST(algorithm, copies_both_sides) {
  kinds::each<level::input>([](auto it) {
    const int row[] = {1, 2, 3, 4, 5};
    long even[4] = {};
    int odd[4] = {};
    const auto is_even = [](int x) { return kinds::answer{x % 2 == 0}; };
    const auto ends = hs::partition_copy(it(row + 0), it(row + 5), it(even + 0),
                                         it(odd + 0), is_even);
    CHECK(place(ends.first) == even + 2 && place(ends.second) == odd + 3);
    CHECK(kinds::holds(even, {2, 4, 0, 0}));
    CHECK(kinds::holds(odd, {1, 3, 5, 0}));
  });
}

TEST(algorithm, splits_what_only_moves) { // list and unique_ptr of std.
  std::list<std::unique_ptr<std::string>> row;
  for (int i = 0; i < 40; ++i) {
    row.push_back(std::make_unique<std::string>(std::to_string(i)));
  }
  const auto is_short = [](const auto &x) { return x->size() == 1; };
  row.reverse();
  const auto border = hs::stable_partition(row.begin(), row.end(), is_short);
  CHECK(std::distance(row.begin(), border) == 10);
  CHECK(**row.begin() == "9" && **border == "39" && *row.back() == "10");
  CHECK(hs::partition_point(row.begin(), row.end(), is_short) == border);
}

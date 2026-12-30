// reverse and rotate.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>

#include <algorithm>
#include <string>
#include <vector>

namespace hs = headstart;
using kinds::careful;
using kinds::level;
using kinds::place;

namespace {
template <class Make> constexpr void check_reverse(Make it, int count) {
  int row[] = {1, 2, 3, 4, 5, 6};
  hs::reverse(it(row), it(row + count));
  for (int i = 0; i < 6; ++i) {
    CHECK_EQ(row[i], i < count ? count - i : i + 1);
  }
}
/// Rotates the beginning of a row by every number of places.
template <class Make> constexpr void check_rotate(Make it, int count) {
  for (int middle = 0; middle <= count; ++middle) {
    int row[] = {0, 1, 2, 3, 4, 5, 6};
    const auto old_first =
        hs::rotate(it(row), it(row + middle), it(row + count));
    CHECK(place(old_first) == row + (count - middle));
    for (int i = 0; i < 7; ++i) {
      CHECK_EQ(row[i], i < count ? (i + middle) % count : i);
    }
  }
}
} // namespace

CONSTEXPR_TEST(algorithm, reverses_with_all_kinds) {
  kinds::each<level::bidirectional>([](auto it) {
    for (int count = 0; count <= 5; ++count) {
      check_reverse(it, count);
    }
  });
}

CONSTEXPR_TEST(algorithm, rotates_with_all_kinds) {
  kinds::each<level::forward>([](auto it) {
    for (int count = 0; count <= 6; ++count) {
      check_rotate(it, count);
    }
  });
}

CONSTEXPR_TEST(algorithm, turns_objects) {
  careful row[] = {1, 2, 3};
  hs::reverse(row, row + 3);
  CHECK(kinds::holds(row, {careful(3), careful(2), careful(1)}));
  CHECK(hs::rotate(row, row + 1, row + 3) == row + 2);
  CHECK(kinds::holds(row, {careful(2), careful(1), careful(3)}));
  int *const nowhere = nullptr;
  hs::reverse(nowhere, nowhere);
  CHECK(hs::rotate(nowhere, nowhere, nowhere) == nullptr);
}

namespace {
struct with_swap {
  int value;
  int swaps = 0;
  friend constexpr void swap(with_swap &a, with_swap &b) {
    const int old = a.value;
    a.value = b.value;
    b.value = old;
    ++a.swaps;
    ++b.swaps;
  }
};
template <hs::size_t Size> struct record {
  unsigned char bytes[Size];
  friend bool operator==(const record &a, const record &b) {
    return std::equal(a.bytes, a.bytes + Size, b.bytes);
  }
};

/// A row whose bytes are all random.
template <class T> std::vector<T> make_row(kinds::dice &dice) {
  std::vector<T> row(static_cast<hs::size_t>(dice.below(900)));
  auto *const bytes = reinterpret_cast<unsigned char *>(row.data());
  for (hs::size_t i = 0; i < row.size() * sizeof(T); ++i) {
    bytes[i] = static_cast<unsigned char>(dice.below(256));
  }
  return row;
}
// GCC 13 for arm64 believes that std::reverse writes in front of a row.
HEADSTART_TRUSTED_WRITES_BEGIN
/// Turns and rotates rows of many lengths as std does.
template <class T> void check_as_std() {
  kinds::dice dice;
  for (int round = 0; round < 300; ++round) {
    std::vector<T> ours = make_row<T>(dice);
    std::vector<T> theirs = ours;
    const int size = static_cast<int>(ours.size());
    const int middle =
        round % 3 == 0 ? dice.below(size / 20 + 1) : dice.below(size + 1);
    T *const first = ours.data();
    CHECK(hs::rotate(first, first + middle, first + size) ==
          first + (size - middle));
    std::rotate(theirs.begin(), theirs.begin() + middle, theirs.end());
    CHECK(ours == theirs);
    hs::reverse(first, first + size);
    std::reverse(theirs.begin(), theirs.end());
    CHECK(ours == theirs);
  }
}
HEADSTART_TRUSTED_WRITES_END
} // namespace

CONSTEXPR_TEST(algorithm, uses_the_swap_of_a_type) {
  with_swap row[] = {{1}, {2}, {3}, {4}};
  hs::reverse(row, row + 4);
  CHECK(row[0].value == 4 && row[3].value == 1);
  CHECK(row[0].swaps == 1 && row[2].swaps == 1);
}

// At run time only, as they need memory. Two blocks of more than 1024 bytes
// take another way than small ones.
TEST(algorithm, turns_blocks_as_std_does) {
  check_as_std<unsigned char>();
  check_as_std<unsigned short>();
  check_as_std<int>();
  check_as_std<record<3>>();
  check_as_std<record<20>>();
}
TEST(algorithm, turns_strings) {
  std::vector<std::string> row = {"one", "two", "three", "four", "five"};
  hs::rotate(row.begin(), row.begin() + 2, row.end());
  CHECK(row[0] == "three" && row[3] == "one");
  hs::reverse(row.begin(), row.end());
  CHECK(row[0] == "two" && row[4] == "three");
}

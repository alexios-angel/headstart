// shuffle and sample.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/numeric.hpp>

#include <random>
#include <string>
#include <vector>

namespace hs = headstart;
using kinds::careful;
using kinds::level;

namespace {
/// Generators with different numbers of values. The first one has all of 64
/// bits, the others give a part of them.
struct wide_random {
  using result_type = unsigned long long;
  unsigned long long state = 5;
  static constexpr result_type(min)() { return 0; }
  static constexpr result_type(max)() { return ~0ULL; }
  constexpr result_type operator()() {
    state += 0x9e3779b97f4a7c15U;
    unsigned long long mixed = (state ^ (state >> 30)) * 0xbf58476d1ce4e5b9U;
    mixed = (mixed ^ (mixed >> 27)) * 0x94d049bb133111ebU;
    return mixed ^ (mixed >> 31);
  }
};
template <class T, T Min, T Max> struct small_random {
  using result_type = T;
  wide_random source;
  static constexpr T(min)() { return Min; }
  static constexpr T(max)() { return Max; }
  constexpr T operator()() {
    // There are so many more of them that this is fair enough.
    const auto values = static_cast<unsigned long long>(Max - Min) + 1;
    return static_cast<T>(Min + static_cast<T>(source() % values));
  }
};
using half_random = small_random<unsigned, 0, ~0U>;
using odd_random = small_random<unsigned, 1, 2147483646>;
using coin = small_random<unsigned char, 0, 1>;
using three_faces = small_random<unsigned short, 7, 9>;

/// Calls a test with each of the generators.
template <class Test> constexpr void each_random(Test test) {
  test(wide_random());
  test(half_random());
  test(odd_random());
  test(coin());
  test(three_faces());
}

/// Samples numbers from 1 to 9 with one kind of iterator.
template <class Make> constexpr void sample_some(Make it, int wanted) {
  using iterator = decltype(it(static_cast<const int *>(nullptr)));
  const bool stays_in_order = hs::detail::level_of<iterator> > level::input;
  const int row[] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
  int chosen[12] = {};
  half_random random;
  const int *const end =
      hs::sample(it(row + 0), it(row + 9), chosen, wanted, random);
  const int count = wanted < 9 ? wanted : 9;
  CHECK_EQ(end - chosen, count);
  int found = 0;
  for (int i = 0; i < count; ++i) {
    CHECK((found & (1 << chosen[i])) == 0); // Nobody is chosen twice.
    found |= 1 << chosen[i];
    CHECK(i == 0 || !stays_in_order || chosen[i - 1] < chosen[i]);
  }
  CHECK((found & 1) == 0 && chosen[count] == 0);
}
} // namespace

CONSTEXPR_TEST(algorithm, shuffles_with_all_kinds) {
  kinds::each<level::random_access>([](auto it) {
    careful row[9] = {};
    for (int i = 0; i < 9; ++i) {
      row[i] = i;
    }
    half_random random;
    hs::shuffle(it(row + 1), it(row + 8), random);
    int found = 0;
    for (int i = 1; i < 8; ++i) {
      CHECK(!row[i].is_moved);
      found |= 1 << row[i].value;
    }
    CHECK_EQ(found, 254); // Each of them once.
    CHECK(row[0].value == 0 && row[8].value == 8);
    hs::shuffle(it(row + 0), it(row + 0), random);
    hs::shuffle(it(row + 0), it(row + 1), wide_random());
    CHECK_EQ(row[0].value, 0);
  });
}
CONSTEXPR_TEST(algorithm, shuffles_with_all_generators) {
  each_random([](auto random) {
    int row[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    const int before[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    hs::shuffle(row, row + 10, random);
    CHECK(kinds::has_all_of(row, before, 10));
    int moved = 0;
    for (int i = 0; i < 10; ++i) {
      moved += row[i] != before[i] ? 1 : 0;
    }
    CHECK(moved >= 5);
  });
}
// Nobody can copy an array, but the rows of a table can change places. In a
// constant Visual Studio takes the name of the first row for the whole table,
// and (&row)[0] is that row for every compiler, see docs/not-constexpr.md.
CONSTEXPR_TEST(algorithm, shuffles_the_rows_of_a_table) {
  int table[4][2] = {{1, 10}, {2, 20}, {3, 30}, {4, 40}};
  hs::shuffle(table, table + 4, wide_random());
  int sum = 0;
  for (const auto &row : table) {
    sum += (&row)[0][0];
    CHECK_EQ((&row)[0][1], 10 * (&row)[0][0]);
  }
  CHECK_EQ(sum, 10);
}
CONSTEXPR_TEST(algorithm, picks_numbers_that_are_low_enough) {
  each_random([](auto random) {
    for (unsigned count = 1; count < 12; ++count) {
      CHECK(hs::detail::pick_below(random, count) < count);
    }
    bool is_large = false;
    for (int i = 0; i < 8; ++i) { // These need more than 32 bits.
      const auto picked = hs::detail::pick_below(random, 1ULL << 40);
      CHECK(picked < 1ULL << 40);
      is_large = is_large || picked > 1ULL << 38;
    }
    CHECK(is_large);
  });
}
CONSTEXPR_TEST(algorithm, picks_two_numbers_at_once) {
  wide_random wide;
  half_random half;
  for (const unsigned long long count : {2ULL, 3ULL, 10ULL, 16384ULL}) {
    unsigned long long largest = 0;
    for (int i = 0; i < 40; ++i) {
      const hs::detail::two_picks a = hs::detail::pick_two(wide, count);
      const hs::detail::two_picks b = hs::detail::pick_two(half, count);
      CHECK(a.first < count && a.second < count - 1);
      CHECK(b.first < count && b.second < count - 1);
      largest = (hs::max)(largest, (hs::max)(a.first, b.first));
    }
    CHECK(largest >= count - (count / 8) - 1);
  }
}
CONSTEXPR_TEST(algorithm, samples_with_all_kinds) {
  kinds::each<level::input>([](auto it) {
    for (int wanted = 0; wanted <= 11; ++wanted) {
      sample_some(it, wanted);
    }
    const int row[] = {1, 2, 3};
    int none = 0;
    CHECK(hs::sample(it(row + 0), it(row + 0), &none, 1, coin()) == &none);
    CHECK(hs::sample(it(row + 0), it(row + 3), &none, -1, coin()) == &none);
    CHECK_EQ(none, 0);
  });
}

namespace {
/// Whether something that comes up `expected` times on average came up nearly
/// so often. Of a fair one, one time in 20 million is further off.
bool is_fair(int found, int expected) {
  const double off = found - expected;
  return off * off < 30.0 * expected;
}
/// Chooses three of seven numbers many times, and counts how often each comes.
template <class Make, class Random>
void sample_fairly(Make it, Random &random) {
  const int row[] = {0, 1, 2, 3, 4, 5, 6};
  int found[7] = {};
  for (int i = 0; i < 7000; ++i) {
    int chosen[3] = {};
    hs::sample(it(row + 0), it(row + 7), chosen, 3U, random);
    ++found[chosen[0]];
    ++found[chosen[1]];
    ++found[chosen[2]];
  }
  for (const int times : found) {
    CHECK(is_fair(times, 3000));
  }
}
} // namespace

TEST(algorithm, shuffles_into_each_order_as_often) { // Many rounds.
  each_random([](auto random) {
    int found[256] = {};
    for (int i = 0; i < 24000; ++i) {
      int row[] = {0, 1, 2, 3};
      hs::shuffle(row, row + 4, random);
      ++found[(row[0] * 64) + (row[1] * 16) + (row[2] * 4) + row[3]];
    }
    int orders = 0;
    for (const int times : found) {
      orders += times > 0 ? 1 : 0;
      CHECK(times == 0 || is_fair(times, 1000));
    }
    CHECK_EQ(orders, 24);
  });
}
TEST(algorithm, samples_each_element_as_often) { // Many rounds.
  each_random([](auto random) {
    sample_fairly(kinds::pointer_maker(), random);
    sample_fairly(kinds::maker<hs::input_iterator_tag>(), random);
  });
}
TEST(algorithm, shuffles_with_generators_of_std) { // Not in a constant there.
  std::vector<std::string> row;
  for (int i = 0; i < 1000; ++i) {
    row.push_back(std::to_string(i + 1000));
  }
  const auto before = row;
  std::mt19937 random(3);
  hs::shuffle(row.begin(), row.end(), random);
  CHECK(row != before);
  std::minstd_rand other(3);
  hs::shuffle(row.begin(), row.end(), other);
  hs::shuffle(row.begin(), row.end(), std::mt19937_64(3));
  hs::sort(row.begin(), row.end());
  CHECK(row == before);
}
TEST(algorithm, shuffles_a_long_row) { // It is too long for a constant.
  std::vector<int> row(20000);
  hs::iota(row.begin(), row.end(), 0);
  hs::shuffle(row.begin(), row.end(), wide_random());
  int moved = 0;
  std::vector<bool> found(row.size());
  for (hs::size_t i = 0; i < row.size(); ++i) {
    found[static_cast<hs::size_t>(row[i])] = true;
    moved += row[i] != static_cast<int>(i) ? 1 : 0;
  }
  CHECK(moved > 19900);
  CHECK(found == std::vector<bool>(row.size(), true));
}

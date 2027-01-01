// find, find_if and find_if_not.
#if defined(_MSC_VER)
#pragma warning(disable : 4805) // One test looks for a number among bools.
#endif
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>

#include <vector>

namespace hs = headstart;
using kinds::careful;
using kinds::level;
using kinds::place;

namespace {
/// Looks for a value in each place of a row, and where it isn't.
template <class T, int Room = 40> constexpr void check_find(int length) {
  T row[Room] = {};
  for (int at = 0; at < length; ++at) {
    row[at] = static_cast<T>(5);
    CHECK(hs::find(row, row + length, static_cast<T>(5)) == row + at);
    CHECK(hs::find(row, row + at, static_cast<T>(5)) == row + at);
    row[length] = static_cast<T>(5); // The first one counts.
    CHECK(hs::find(row, row + length + 1, static_cast<T>(5)) == row + at);
    row[at] = T();
    CHECK(hs::find(row, row + length, static_cast<T>(5)) == row + length);
    row[length] = T();
  }
}
} // namespace

CONSTEXPR_TEST(algorithm, finds_with_all_kinds) {
  kinds::each<level::input>([](auto in) {
    const int row[] = {3, 1, 4, 1, 5};
    CHECK(place(hs::find(in(row), in(row + 5), 1)) == row + 1);
    CHECK(place(hs::find(in(row), in(row + 5), 5)) == row + 4);
    CHECK(place(hs::find(in(row), in(row + 5), 9)) == row + 5);
    CHECK(place(hs::find(in(row), in(row), 3)) == row);
    const auto even = [](int x) { return kinds::answer{x % 2 == 0}; };
    CHECK(place(hs::find_if(in(row), in(row + 5), even)) == row + 2);
    CHECK(place(hs::find_if(in(row + 3), in(row + 5), even)) == row + 5);
    CHECK(place(hs::find_if_not(in(row), in(row + 5), even)) == row);
    CHECK(place(hs::find_if_not(in(row + 2), in(row + 5), even)) == row + 3);
    CHECK(place(hs::find_if_not(in(row + 2), in(row + 3), even)) == row + 3);
  });
}

CONSTEXPR_TEST(algorithm, finds_in_each_place) {
  for (const int length : {0, 1, 2, 9, 17}) {
    check_find<char>(length);
    check_find<unsigned char>(length);
    check_find<short>(length);
    check_find<int>(length);
    check_find<long long>(length);
    check_find<double>(length);
  }
}
// At run time only, as a constant would take too many steps.
TEST(algorithm, finds_in_every_place) {
  for (int length = 0; length < 39; ++length) {
    check_find<signed char>(length);
    check_find<unsigned short>(length);
    check_find<unsigned>(length);
    check_find<unsigned long long>(length);
    check_find<float>(length);
  }
}

// A long row is read in blocks of 64 bytes, but only at run time.
TEST(algorithm, finds_in_long_rows) {
  for (const int length : {40, 63, 64, 65, 149}) {
    check_find<char, 150>(length);
    check_find<bool, 150>(length);
    check_find<unsigned short, 150>(length);
    check_find<int, 150>(length);
    check_find<long long, 150>(length);
    check_find<float, 150>(length);
    check_find<double, 150>(length);
    check_find<long double, 150>(length);
  }
}
TEST(algorithm, finds_equal_numbers_in_long_rows) { // For the same reason.
  double row[40] = {};
  hs::fill(row, row + 40, __builtin_nan(""));
  row[37] = -0.0;
  CHECK(hs::find(row, row + 40, 0.0) == row + 37);
  CHECK(hs::find(row, row + 40, 0) == row + 37);
  CHECK(hs::find(row, row + 40, row[0]) == row + 40);
  short numbers[40] = {};
  numbers[30] = 5;
  CHECK(hs::find(numbers, numbers + 40, 65541) == numbers + 40);
  CHECK(hs::find(numbers, numbers + 40, 5LL) == numbers + 30);
  CHECK(hs::find(numbers, numbers + 40, 5.0) == numbers + 30);
}

// A number of another type is only found if an element is equal to it.
CONSTEXPR_TEST(algorithm, finds_numbers_of_another_type) {
  const unsigned char bytes[] = {1, 44, 255};
  CHECK(hs::find(bytes, bytes + 3, 300) == bytes + 3); // 300 - 256 is 44.
  CHECK(hs::find(bytes, bytes + 3, -1) == bytes + 3);
  CHECK(hs::find(bytes, bytes + 3, 255) == bytes + 2);
  CHECK(hs::find(bytes, bytes + 3, 44LL) == bytes + 1);
  const signed char letters[] = {1, -1, 100};
  CHECK(hs::find(letters, letters + 3, 255) == letters + 3);
  CHECK(hs::find(letters, letters + 3, -1) == letters + 1);
  const bool answers[] = {false, true};
  CHECK(hs::find(answers, answers + 2, 1) == answers + 1);
  CHECK(hs::find(answers, answers + 2, 2) == answers + 2);
  const int numbers[] = {1, 2};
  CHECK(hs::find(numbers, numbers + 2, 2.0) == numbers + 1);
  CHECK(hs::find(numbers, numbers + 2, 1.5) == numbers + 2);
  CHECK(hs::find(numbers, numbers + 2, (1LL << 32) + 1) == numbers + 2);
}

// The compiler knows this text, and the search begins inside of it. GCC 14 to
// 16 get this wrong when a constexpr function asks for a byte by itself.
CONSTEXPR_TEST(algorithm, finds_inside_of_a_text) {
  const char *const text = "hello";
  CHECK(hs::find(text, text + 5, 'l') == text + 2);
  CHECK(hs::find(text + 3, text + 5, 'l') == text + 3);
  CHECK(hs::find(text + 1, text + 5, 'h') == text + 5);
  CHECK(hs::find(text + 4, text + 6, '\0') == text + 5);
}

CONSTEXPR_TEST(algorithm, finds_objects_and_pointers) {
  const careful row[] = {1, 2, 3};
  CHECK(hs::find(row, row + 3, careful(2)) == row + 1);
  CHECK(hs::find(row, row + 3, 3) == row + 2);
  const int *const pointers[] = {&row[0].value, nullptr};
  CHECK(hs::find(pointers, pointers + 2, nullptr) == pointers + 1);
  const double doubles[] = {__builtin_nan(""), -0.0};
  CHECK(hs::find(doubles, doubles + 2, 0.0) == doubles + 1);
  CHECK(hs::find(doubles, doubles + 1, doubles[0]) == doubles + 1);
  int *const nowhere = nullptr;
  CHECK(hs::find(nowhere, nowhere, 1) == nullptr);
  char *const no_text = nullptr;
  CHECK(hs::find(no_text, no_text, 'a') == nullptr);
}

CONSTEXPR_TEST(algorithm, stops_at_what_it_has_found) {
  const int row[] = {1, 2, 3, 4};
  int asked = 0;
  const auto is_three = [&asked](int x) {
    ++asked;
    return x == 3;
  };
  CHECK(hs::find_if(row, row + 4, is_three) == row + 2);
  CHECK_EQ(asked, 3);
}

// equal, mismatch and lexicographical_compare.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>

#include <algorithm>
#include <vector>

namespace hs = headstart;
using kinds::careful;
using kinds::level;
using kinds::place;

namespace {
constexpr auto same_half = [](int a, int b) {
  return kinds::answer{a / 2 == b / 2};
};

/// Two rows that differ in one place, or nowhere if that is behind the end.
template <class T, int Room = 40>
constexpr void check_difference(int length, int step = 1) {
  T a[Room] = {};
  T b[Room] = {};
  for (int i = 0; i < Room; ++i) {
    a[i] = static_cast<T>(i % 50);
    b[i] = static_cast<T>(i % 50);
  }
  for (int at = length % step; at <= length; at += step) {
    const T old = b[at];
    b[at] = static_cast<T>(77);
    const auto found = hs::mismatch(a, a + length, b);
    CHECK(found.first == a + at && found.second == b + at);
    CHECK(hs::mismatch(b, b + length, a, a + Room).first == b + at);
    CHECK_EQ(hs::equal(a, a + length, b), at == length);
    CHECK_EQ(hs::equal(b, b + length, a, a + length), at == length);
    CHECK(!hs::equal(a, a + length, b, b + length + 1));
    CHECK_EQ(hs::lexicographical_compare(a, a + length, b, b + length),
             at != length);
    CHECK(!hs::lexicographical_compare(b, b + length, a, a + length));
    CHECK(hs::lexicographical_compare(a, a + length, b, b + length + 1));
    b[at] = old;
  }
}

/// What the standard says about lexicographical_compare.
constexpr bool comes_first(const int *a, int a_size, const int *b, int b_size) {
  for (int i = 0; i < a_size && i < b_size; ++i) {
    if (a[i] != b[i]) {
      return a[i] < b[i];
    }
  }
  return a_size < b_size;
}
} // namespace

CONSTEXPR_TEST(algorithm, compares_with_all_kinds) {
  kinds::each<level::input>([](auto in) {
    kinds::each<level::input>([&in](auto other) {
      const int a[] = {1, 2, 3, 4};
      const int b[] = {1, 2, 5, 4, 6};
      const auto found = hs::mismatch(in(a), in(a + 4), other(b));
      CHECK(place(found.first) == a + 2 && place(found.second) == b + 2);
      const auto all = hs::mismatch(in(a), in(a + 4), other(b), other(b + 2));
      CHECK(place(all.first) == a + 2 && place(all.second) == b + 2);
      const auto near = hs::mismatch(in(a + 1), in(a + 4), other(b + 1),
                                     other(b + 5), same_half);
      CHECK(place(near.first) == a + 2 && place(near.second) == b + 2);
      CHECK(place(hs::mismatch(in(a), in(a + 2), other(b), same_half).first) ==
            a + 2);
      CHECK(hs::equal(in(a), in(a + 2), other(b)));
      CHECK(!hs::equal(in(a), in(a + 3), other(b)));
      CHECK(hs::equal(in(a), in(a + 2), other(b), other(b + 2)));
      CHECK(!hs::equal(in(a), in(a + 2), other(b), other(b + 3)));
      CHECK(!hs::equal(in(a), in(a + 2), other(b), other(b + 1)));
      CHECK(hs::equal(in(a), in(a + 2), other(b), same_half));
      CHECK(!hs::equal(in(a), in(a + 3), other(b), same_half));
      CHECK(hs::equal(in(a), in(a), other(b), other(b), same_half));
      CHECK(!hs::equal(in(a), in(a + 3), other(b), other(b + 3), same_half));
      CHECK(hs::lexicographical_compare(in(a), in(a + 4), other(b),
                                        other(b + 5)));
      CHECK(!hs::lexicographical_compare(in(a), in(a + 2), other(b),
                                         other(b + 2)));
      CHECK(hs::lexicographical_compare(in(a), in(a), other(b), other(b + 1)));
    });
  });
}

CONSTEXPR_TEST(algorithm, finds_a_difference_in_bytes) {
  for (const int length : {0, 1, 7, 8, 9, 17}) {
    check_difference<char>(length);
    check_difference<unsigned char>(length);
  }
}
CONSTEXPR_TEST(algorithm, finds_a_difference_in_numbers) {
  for (const int length : {0, 1, 2, 3, 9}) {
    check_difference<short>(length);
    check_difference<int>(length);
    check_difference<unsigned long long>(length);
    check_difference<double>(length);
  }
}
// At run time only, as a constant would take too many steps.
TEST(algorithm, finds_a_difference_in_every_place) {
  for (int length = 0; length < 39; ++length) {
    check_difference<char>(length);
    check_difference<unsigned short>(length);
    check_difference<int>(length);
    check_difference<long long>(length);
    check_difference<float>(length);
  }
}

TEST(algorithm, finds_a_difference_in_long_rows) { // For the same reason.
  for (const int length : {63, 64, 65, 96, 97, 500, 1100, 1599}) {
    check_difference<char, 1600>(length, 7);
    check_difference<unsigned char, 1600>(length, 7);
    check_difference<short, 1600>(length, 13);
    check_difference<int, 1600>(length, 17);
  }
}

// The compiler knows these texts, and the search begins inside of them. GCC 14
// to 16 get this wrong when a constexpr function asks for a byte by itself.
CONSTEXPR_TEST(algorithm, compares_inside_of_a_text) {
  const char *const text = "hello, hello";
  CHECK(hs::equal(text + 1, text + 5, "ello"));
  CHECK(hs::equal(text + 7, text + 12, text));
  CHECK(!hs::equal(text + 2, text + 5, "ell"));
  CHECK(hs::mismatch(text + 7, text + 12, text + 1).first == text + 7);
  CHECK(hs::mismatch(text + 2, text + 5, "llama").first == text + 4);
  CHECK(hs::lexicographical_compare(text + 1, text + 5, text + 2, text + 5));
  CHECK(!hs::lexicographical_compare(text + 2, text + 5, text + 1, text + 5));
}

CONSTEXPR_TEST(algorithm, orders_all_short_rows) {
  int a[3] = {};
  int b[3] = {};
  for (int number = 0; number < 27 * 27; number += 5) {
    int rest = number;
    for (int i = 0; i < 3; ++i) {
      a[i] = (rest % 3) - 1;
      rest /= 3;
    }
    for (int i = 0; i < 3; ++i) {
      b[i] = (rest % 3) - 1;
      rest /= 3;
    }
    const int a_size = number % 4;
    const int b_size = number / 4 % 4;
    const bool expected = comes_first(a, a_size, b, b_size);
    CHECK_EQ(hs::lexicographical_compare(a, a + a_size, b, b + b_size),
             expected);
    CHECK_EQ(hs::lexicographical_compare(
                 a, a + a_size, b, b + b_size,
                 [](int x, int y) { return kinds::answer{x < y}; }),
             expected);
  }
}

CONSTEXPR_TEST(algorithm, orders_bytes_as_their_type_does) {
  const signed char low[] = {-1};
  const signed char high[] = {1};
  CHECK(hs::lexicographical_compare(low, low + 1, high, high + 1));
  const unsigned char small[] = {1};
  const unsigned char large[] = {255};
  CHECK(hs::lexicographical_compare(small, small + 1, large, large + 1));
  // In memory, 1 comes before 256 only if the highest byte is the first one.
  const int one[] = {256};
  const int other[] = {1};
  CHECK(!hs::lexicographical_compare(one, one + 1, other, other + 1));
}

CONSTEXPR_TEST(algorithm, compares_values_and_not_bytes) {
  const double zero[] = {0.0, 1.0};
  const double negative[] = {-0.0, 1.0};
  CHECK(hs::equal(zero, zero + 2, negative));
  CHECK(hs::mismatch(zero, zero + 2, negative).first == zero + 2);
  const double nan[] = {__builtin_nan("")};
  CHECK(!hs::equal(nan, nan + 1, nan));
  const int numbers[] = {1, 2};
  const long long wide[] = {1, 2};
  CHECK(hs::equal(numbers, numbers + 2, wide));
  const careful objects[] = {1, 2};
  CHECK(hs::equal(objects, objects + 2, numbers));
  int *const nowhere = nullptr;
  CHECK(hs::equal(nowhere, nowhere, nowhere));
  CHECK(hs::mismatch(nowhere, nowhere, nowhere).first == nullptr);
  CHECK(!hs::lexicographical_compare(nowhere, nowhere, nowhere, nowhere));
}

CONSTEXPR_TEST(algorithm, asks_no_more_than_needed) {
  const int a[] = {1, 2, 3, 4};
  const int b[] = {1, 2, 5, 4, 6};
  int asked = 0;
  const auto same = [&asked](int x, int y) {
    ++asked;
    return x == y;
  };
  // Of different lengths, which is known at once.
  CHECK(!hs::equal(a, a + 4, b, b + 5, same));
  CHECK_EQ(asked, 0);
  CHECK(!hs::equal(a, a + 4, b, b + 4, same));
  CHECK_EQ(asked, 3);
  const auto less = [&asked](int x, int y) {
    ++asked;
    return x < y;
  };
  asked = 0;
  CHECK(hs::lexicographical_compare(a, a + 4, b, b + 5, less));
  CHECK_EQ(asked, 5);
}

// At run time only, as the functions of std aren't constexpr in C++17.
TEST(algorithm, compares_as_std_does) {
  kinds::dice dice;
  for (int round = 0; round < 2000; ++round) {
    std::vector<int> a(static_cast<hs::size_t>(dice.below(30)));
    std::vector<int> b(static_cast<hs::size_t>(dice.below(30)));
    for (int &x : a) {
      x = dice.below(20) == 0 ? -1 : 0;
    }
    for (int &x : b) {
      x = dice.below(20) == 0 ? 1 : 0;
    }
    CHECK_EQ(
        hs::equal(a.data(), a.data() + a.size(), b.data(), b.data() + b.size()),
        a == b);
    CHECK_EQ(hs::lexicographical_compare(a.data(), a.data() + a.size(),
                                         b.data(), b.data() + b.size()),
             a < b);
    CHECK(hs::mismatch(a.begin(), a.end(), b.begin(), b.end()).first ==
          std::mismatch(a.begin(), a.end(), b.begin(), b.end()).first);
  }
}

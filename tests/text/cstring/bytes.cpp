#include "check.hpp"

#include <headstart/cstring.hpp>

namespace hs = headstart;

struct point {
  short x, y;
};

CONSTEXPR_TEST(cstring, copies_equal_types) {
  const int from[] = {1, 2, 3, 4};
  int to[4] = {};
  hs::memcpy(to, from, sizeof(from));
  CHECK(to[0] == 1 && to[3] == 4);
  hs::memmove(to + 1, to, 3 * sizeof(int));
  CHECK(to[0] == 1 && to[1] == 1 && to[2] == 2 && to[3] == 3);
  hs::memmove(to, to + 1, 3 * sizeof(int));
  CHECK(to[0] == 1 && to[1] == 2 && to[2] == 3 && to[3] == 3);
  hs::memmove(to, to, sizeof(to));
  CHECK(to[1] == 2);
  const double *places[2] = {};
  const double *others[2] = {};
  hs::memcpy(places, others, sizeof(places));
  CHECK(places[0] == nullptr);
}

#if !(HEADSTART_GCC && HEADSTART_GCC < 11)
CONSTEXPR_TEST(cstring, copies_the_bytes_of_another_type) {
  const unsigned short pair[] = {0x1111, 0x2222};
  unsigned number = 0;
  hs::memcpy(&number, pair, sizeof(number));
  CHECK(number == 0x11112222 || number == 0x22221111);
  point place = {};
  hs::memcpy(&place, &number, sizeof(number));
  CHECK(place.x == 0x1111 && place.y == 0x2222);
  unsigned char bytes[6] = {9, 9, 9, 9, 9, 9};
  hs::memcpy(bytes + 1, pair, 3);
  CHECK(bytes[0] == 9 && bytes[1] == 0x11 && bytes[3] == 0x22 && bytes[4] == 9);
  hs::memcpy(&number, "\x33\x33\x33", 3); // three of its four bytes
  CHECK(number == 0x33333322 || number == 0x22333333);
}
CONSTEXPR_TEST(cstring, fills_and_compares_bytes) {
  unsigned numbers[3] = {1, 2, 3};
  CHECK(hs::memcmp(numbers, numbers, sizeof(numbers)) == 0);
  hs::memset(numbers, 0x55, 2 * sizeof(unsigned));
  CHECK(numbers[0] == 0x55555555 && numbers[1] == 0x55555555 &&
        numbers[2] == 3);
  hs::memset(numbers, 0, sizeof(numbers));
  CHECK(numbers[0] == 0 && numbers[2] == 0);
  const unsigned char bytes[] = {0, 0, 0, 1};
  CHECK(hs::memcmp(numbers, bytes, 3) == 0 &&
        hs::memcmp(numbers, bytes, 4) < 0);
  CHECK(hs::memcmp(bytes, numbers, 4) > 0 &&
        hs::memcmp(bytes, numbers, 0) == 0);
}
#endif
CONSTEXPR_TEST(cstring, empties_pointers) {
  int number = 0;
  int *places[] = {&number, &number};
  hs::memset(places, 0, sizeof(places));
  CHECK(places[0] == nullptr && places[1] == nullptr);
}

CONSTEXPR_TEST(cstring, finds_a_byte) {
  const char *text = "abcabc";
  CHECK(hs::memchr(text, 'c', 6) == text + 2);
  CHECK(hs::memchr(text, 'c', 2) == nullptr &&
        hs::memchr(text, 'x', 6) == nullptr);
  unsigned char bytes[] = {1, 0xff};
  unsigned char *const found = hs::memchr(bytes, 0xff, 2);
  *found = 3;
  CHECK_EQ(bytes[1], 3);
}

// A void * says nothing about its type, so a constant can't use it.
TEST(cstring, works_with_pointers_without_a_type) {
  int from[] = {1, 2};
  int to[2] = {};
  void *const place = to;
  const void *const source = from;
  CHECK(hs::memcpy(place, source, sizeof(from)) == place);
  CHECK(to[1] == 2 && hs::memcmp(place, source, sizeof(from)) == 0);
  CHECK(hs::memset(place, 0, sizeof(int)) == place && to[0] == 0);
  CHECK(hs::memmove(place, source, sizeof(int)) == place && to[0] == 1);
  char text[] = "ab";
  void *const letters = text;
  CHECK(hs::memchr(letters, 'b', 2) == text + 1);
  CHECK(hs::memchr(static_cast<const void *>(text), 'x', 2) == nullptr);
}

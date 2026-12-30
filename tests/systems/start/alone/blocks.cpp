// The functions that compilers call for blocks of bytes, and for counting bits.
#include "alone.hpp"

static char bytes[4000];

int main() {
  for (alone::size_t i = 0; i < sizeof(bytes); ++i) {
    bytes[i] = static_cast<char>(i * 7);
  }
  char copy[sizeof(bytes)];
  char *const to = alone::hidden(copy);
  CHECK(memcpy(to, bytes, sizeof(bytes)) == to);
  CHECK(memcmp(to, bytes, sizeof(bytes)) == 0);
  CHECK(memmove(to + 1, to, 3000) == to + 1);
  CHECK(bcmp(to + 1, bytes, 3000) == 0 && copy[3001] == bytes[3001]);
  CHECK(memset(to, 5, 3000) == to);
  CHECK(copy[0] == 5 && copy[2999] == 5 && copy[3000] == bytes[2999]);
  CHECK(memcmp(to, bytes, 2) > 0 && memcmp(bytes, to, 2) < 0);
  CHECK(__builtin_memchr(to, bytes[2999], sizeof(bytes)) == to + 3000);
  CHECK(__builtin_memchr(to, 6, 3000) == nullptr);
  CHECK(strlen(alone::hidden("four")) == 4);
  CHECK(__builtin_popcountll(alone::hidden(0xf00f000000000001ULL)) == 9);
  for (int i = 0; i < 64; ++i) {
    const unsigned long long bit = alone::hidden(1ULL << i);
    CHECK(__builtin_clzll(bit) == 63 - i && __builtin_ctzll(bit) == i);
    CHECK(__builtin_clzll(bit | 1) == 63 - i);
    CHECK(__builtin_ctzll(bit | (1ULL << 63)) == i);
  }
  return alone::wrong;
}

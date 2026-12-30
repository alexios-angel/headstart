// Thread-local variables that begin at a multiple of a large number.
#include "alone.hpp"

struct alignas(256) wide {
  int numbers[3];
};
static thread_local wide numbers = {{1, 2, 3}};
alignas(4096) static thread_local char page[8] = "page";
static thread_local int behind = 5;
static thread_local char zeros[3];

int main() {
  CHECK(reinterpret_cast<alone::size_t>(alone::hidden(&numbers)) % 256 == 0);
  CHECK(reinterpret_cast<alone::size_t>(alone::hidden(&page)) % 4096 == 0);
  CHECK(numbers.numbers[0] == 1 && numbers.numbers[2] == 3);
  CHECK(page[0] == 'p' && page[3] == 'e' && page[7] == '\0');
  CHECK(behind == 5 && zeros[0] == 0 && zeros[2] == 0);
  behind = 6;
  CHECK(alone::hidden(&behind)[0] == 6);
  return alone::wrong;
}

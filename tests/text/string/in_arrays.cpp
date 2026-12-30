// An array of strings or vectors that grow while a constant is worked out.
#include "check.hpp"

#include <headstart/array.hpp>
#include <headstart/string.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;

namespace {
template <class Strings, class Vectors>
HEADSTART_CONSTEXPR20 void grow(Strings &words, Vectors &numbers) {
  words[0] = "a long text that needs memory of its own";
  words[1].reserve(100);
  words[1] += 'x';
  numbers[1].push_back(7);
  CHECK_EQ(words[0].size(), 40U);
  CHECK(words[1] == "x");
  CHECK(numbers[0].empty());
  CHECK_EQ(numbers[1].back(), 7);
}
} // namespace

#if HEADSTART_GCC == 13 // See docs/not-constexpr.md.
TEST(string, arrays_of_empty_ones_grow) {
#else
CONSTEXPR_20_TEST(string, arrays_of_empty_ones_grow) {
#endif
  hs::string words[2];
  hs::vector<int> numbers[2];
  grow(words, numbers);
}

CONSTEXPR_20_TEST(string, arrays_with_first_values_grow) {
  hs::string words[2]{{}, {}};
  hs::vector<int> numbers[2]{{}, {}};
  grow(words, numbers);
  hs::array<hs::string, 2> more;
  hs::array<hs::vector<int>, 2> others;
  grow(more, others);
}

// An array of strings or vectors that grow while a constant is worked out.
#include "../in_arrays.hpp"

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

CONSTEXPR_20_TEST(string, changes_as_the_second_of_an_array) {
  hs::string both[2]{{}, {}};
  hs::string &one = both[1];
  one.push_back('b');
  one.insert(one.begin(), 'a');
  one.insert(2, "de");
  one.insert(one.begin() + 2, 1, 'c');
  one.append(3, 'f').append("gh").append_range(hs::string_view("ij"));
  CHECK(one == "abcdefffghij");
  one.erase(6, 2);
  one.erase(one.begin());
  one.replace(0, 2, "xyz");
  one.pop_back();
  CHECK(one == "xyzdefghi");
  CHECK_EQ(erase(one, 'x'), 1U);
  one.resize(3);
  one.reserve(50);
  CHECK(one.capacity() >= 50U);
  one.shrink_to_fit();
  CHECK_EQ(one.c_str()[3], '\0');

  both[0] = one;
  CHECK(both[0] == one);
  one.assign("a text that needs memory of its own");
  one.swap(both[0]);
  CHECK(one == "yzd");
  one = static_cast<hs::string &&>(both[0]);
  CHECK_EQ(one.size(), 35U);
  both[0].clear();
  one = "Ada Lovelace";
  ask_second(both);
}

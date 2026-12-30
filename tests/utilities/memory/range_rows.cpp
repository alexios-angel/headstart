// needs: c++20
// Rows of objects in memory that had none, made from ranges.
#include "check.hpp"

#include <headstart/array.hpp>
#include <headstart/memory.hpp>
#include <headstart/string.hpp>
#include <headstart/vector.hpp>

#if HEADSTART_CONCEPTS
namespace ranges = headstart::ranges;
using headstart::string;
using headstart::vector;

namespace {

/// Memory for objects that the test makes and ends itself.
template <class T, headstart::size_t N> struct room {
  constexpr room() : first(headstart::allocator<T>().allocate(N)) {}
  room(const room &) = delete;
  room &operator=(const room &) = delete;
  constexpr ~room() { headstart::allocator<T>().deallocate(first, N); }
  [[nodiscard]] constexpr T *begin() const { return first; }
  [[nodiscard]] constexpr T *end() const { return first + N; }
  T *first;
};

} // namespace

CONSTEXPR_20_TEST(memory, range_one_object) {
  const room<string, 1> memory;
  const string *const made = ranges::construct_at(memory.first, 3U, 'a');
  CHECK(*made == "aaa");
  ranges::destroy_at(memory.first);
  CHECK(!headstart::is_invocable_v<decltype(ranges::construct_at), string *,
                                   vector<int>>);
}

CONSTEXPR_20_TEST(memory, range_from_nothing) {
  const room<string, 3> memory;
  CHECK(ranges::uninitialized_value_construct(memory) == memory.end());
  CHECK(memory.first[2].empty());
  CHECK(ranges::destroy(memory) == memory.end());
  CHECK(ranges::uninitialized_default_construct(memory.begin(), memory.end()) ==
        memory.end());
  CHECK(ranges::destroy_n(memory.begin(), 3) == memory.end());
  CHECK(ranges::uninitialized_value_construct_n(memory.begin(), 2) ==
        memory.first + 2);
  CHECK(ranges::uninitialized_default_construct_n(memory.first + 2, 1) ==
        memory.end());
  ranges::destroy(memory.begin(), memory.end());

  const room<int, 2> numbers;
  ranges::uninitialized_value_construct(numbers);
  CHECK_EQ(numbers.first[0] + numbers.first[1], 0);
}

CONSTEXPR_20_TEST(memory, range_of_one_value) {
  const room<string, 4> memory;
  const string text = "a text that is too long for the string itself";
  CHECK(ranges::uninitialized_fill(memory, text) == memory.end());
  CHECK(memory.first[3] == text);
  ranges::destroy(memory);
  CHECK(ranges::uninitialized_fill_n(memory.begin(), 4, "short") ==
        memory.end());
  CHECK(memory.first[3] == "short");
  ranges::destroy(memory);
  CHECK(ranges::uninitialized_fill(memory.begin(), memory.begin(), text) ==
        memory.begin());
}

CONSTEXPR_20_TEST(memory, range_from_another_one) {
  // Not from {"...", "b"}: GCC 14 ends the strings of such a list twice.
  vector<string> words;
  words.emplace_back("a text that is too long for the string itself");
  words.emplace_back("b");
  const room<string, 3> memory;
  auto copied = ranges::uninitialized_copy(words, memory);
  CHECK(copied.in == words.end() && copied.out == memory.first + 2);
  CHECK(memory.first[0] == words[0] && memory.first[1] == "b");
  // What was moved is empty, and what doesn't fit stays.
  auto moved = ranges::uninitialized_move(words.begin(), words.end(),
                                          memory.first + 2, memory.end());
  CHECK(moved.in == words.begin() + 1 && moved.out == memory.end());
  CHECK(words[0].empty() && words[1] == "b");
  ranges::destroy(memory);

  auto some = ranges::uninitialized_copy_n(words.begin(), 1, memory.begin(),
                                           memory.end());
  CHECK(some.in == words.begin() + 1 && some.out == memory.first + 1);
  auto rest = ranges::uninitialized_move_n(words.begin() + 1, 1,
                                           memory.first + 1, memory.end());
  CHECK(rest.in == words.end() && rest.out == memory.first + 2);
  CHECK(memory.first[1] == "b");
  ranges::destroy_n(memory.first, 2);
}

// Numbers go as one block at run time.
CONSTEXPR_20_TEST(memory, range_of_numbers) {
  const headstart::array<int, 5> five = {1, 2, 3, 4, 5};
  const room<int, 3> memory;
  auto copied = ranges::uninitialized_copy(five, memory);
  CHECK(copied.in == five.begin() + 3 && copied.out == memory.end());
  CHECK_EQ(memory.first[2], 3);
  auto moved = ranges::uninitialized_move_n(five.begin() + 3, 2, memory.begin(),
                                            memory.end());
  CHECK(moved.in == five.end() && moved.out == memory.first + 2);
  CHECK_EQ(memory.first[1], 5);
  // Another type can't be copied as bytes.
  const room<long long, 2> wide;
  ranges::uninitialized_copy(five, wide);
  CHECK_EQ(wide.first[1], 2);
}

#if HEADSTART_EXCEPTIONS
namespace {
struct third_fails {
  third_fails() {
    if (alive == 2) {
      throw 1;
    }
    ++alive;
  }
  third_fails(const third_fails &) : third_fails() {}
  third_fails &operator=(const third_fails &) = default;
  ~third_fails() { --alive; }
  static int alive;
};
int third_fails::alive = 0;
} // namespace

TEST(memory, range_ends_what_it_has_made) {
  const room<third_fails, 4> memory;
  bool caught = false;
  try {
    ranges::uninitialized_value_construct(memory);
  } catch (int) {
    caught = true;
  }
  CHECK(caught);
  CHECK_EQ(third_fails::alive, 0);
}
#endif
#endif

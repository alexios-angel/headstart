#include "check.hpp"

#include <headstart/vector.hpp>

namespace hs = headstart;

CONSTEXPR_20_TEST(vector, keeps_its_memory) {
  hs::vector<int> all;
  all.reserve(10);
  CHECK_EQ(all.capacity(), 10U);
  const int *const place = all.data();
  for (int i = 0; i < 10; ++i) {
    all.push_back(i);
  }
  all.erase(all.begin(), all.begin() + 5);
  all.insert(all.begin(), 5, 1);
  all.assign(10, 3);
  all.clear();
  all.reserve(4);
  CHECK(all.data() == place);
  CHECK_EQ(all.capacity(), 10U);
}

CONSTEXPR_20_TEST(vector, gives_memory_back) {
  hs::vector<int> all{1, 2, 3};
  all.reserve(100);
  all.shrink_to_fit();
  CHECK_EQ(all.capacity(), 3U);
  CHECK(all == hs::vector<int>{1, 2, 3});
  all.clear();
  all.shrink_to_fit();
  CHECK_EQ(all.capacity(), 0U);
  CHECK(all.data() == nullptr);
  all.shrink_to_fit();
  CHECK(all.empty());
}

// So that n elements take a number of moves that grows like n.
CONSTEXPR_20_TEST(vector, doubles_its_memory) {
  hs::vector<int> all;
  hs::size_t blocks = 0;
  hs::size_t capacity = 0;
  for (int i = 0; i < 3000; ++i) {
    all.push_back(i);
    if (all.capacity() != capacity) {
      CHECK(all.capacity() >= 2 * capacity);
      capacity = all.capacity();
      ++blocks;
    }
  }
  CHECK(blocks <= 11);
  CHECK(capacity <= 6000);
}

CONSTEXPR_20_TEST(vector, knows_its_limits) {
  const hs::vector<char> chars;
  const hs::vector<int> ints;
  CHECK_EQ(chars.max_size(), static_cast<hs::size_t>(-1) / 2);
  CHECK_EQ(ints.max_size(), static_cast<hs::size_t>(-1) / 4);
}

#if HEADSTART_EXCEPTIONS
// They only run, because an exception in a constant is an error.
template <class Action>
static void is_too_long(hs::vector<int> all, Action action) {
  const hs::vector<int> before = all;
  bool thrown = false;
  try {
    action(all);
  } catch (const hs::length_error &) {
    thrown = true;
  }
  CHECK(thrown);
  CHECK(all == before);
}
TEST(vector, refuses_what_no_memory_can_hold) {
  using ints = hs::vector<int>;
  const hs::size_t most = ints().max_size();
  is_too_long({1, 2}, [=](ints &all) { all.reserve(most + 1); });
  is_too_long({1, 2}, [=](ints &all) { all.resize(most + 1); });
  is_too_long({1, 2}, [=](ints &all) { all.resize(most + 1, 3); });
  is_too_long({1, 2}, [=](ints &all) { all.insert(all.begin(), most, 3); });
  is_too_long({1, 2}, [=](ints &all) { all.assign(most + 1, 3); });
  is_too_long({}, [=](ints &) { ints(most + 1, 3); });
}

TEST(vector, at_looks_at_the_number) {
  hs::vector<int> all{1, 2};
  const hs::vector<int> &same = all;
  CHECK_EQ(all.at(1), 2);
  CHECK_EQ(same.at(0), 1);
  int thrown = 0;
  for (const hs::size_t i : {hs::size_t{2}, static_cast<hs::size_t>(-1)}) {
    try {
      static_cast<void>(all.at(i));
    } catch (const hs::out_of_range &) {
      ++thrown;
    }
    try {
      static_cast<void>(same.at(i));
    } catch (const hs::out_of_range &) {
      ++thrown;
    }
  }
  CHECK_EQ(thrown, 4);
}
#endif

// What is left when an element can't be made.
#include "check.hpp"

#include <headstart/vector.hpp>

namespace hs = headstart;

#if HEADSTART_EXCEPTIONS
namespace {
int living = 0;
int copies_left = 0;

/// An element whose copies fail when copies_left is used up. With Quiet its
/// moves can't.
template <bool Quiet> struct fragile {
  int value;

  fragile(int number) : value(number) { ++living; }
  fragile(const fragile &other) : value(other.value) {
    if (--copies_left < 0) {
      throw 1;
    }
    ++living;
  }
  fragile(fragile &&other) noexcept(Quiet) : value(other.value) {
    if constexpr (!Quiet) {
      if (--copies_left < 0) {
        throw 1;
      }
    }
    other.value = -1;
    ++living;
  }
  fragile &operator=(const fragile &) = default;
  fragile &operator=(fragile &&other) noexcept {
    value = other.value;
    other.value = -1;
    return *this;
  }
  ~fragile() { --living; }
  friend bool operator==(const fragile &a, const fragile &b) {
    return a.value == b.value;
  }
};

/// Lets an action fail at every copy that it makes. If Whole, the vector has to
/// be as before, else it only has to have elements that live.
template <bool Quiet, bool Whole, class Action>
void fails_well(hs::size_t room, Action action) {
  using element = fragile<Quiet>;
  int failures = 0;
  for (int copies = 0;; ++copies) {
    copies_left = 1000;
    hs::vector<element> all;
    all.reserve(room);
    for (int i = 0; i < 5; ++i) {
      all.emplace_back(i);
    }
    const hs::vector<element> before = all;
    copies_left = copies;
    bool thrown = false;
    try {
      action(all);
    } catch (int) {
      thrown = true;
    }
    copies_left = 1000;
    CHECK_EQ(static_cast<hs::size_t>(living), all.size() + before.size());
    if (!thrown) {
      break;
    }
    ++failures;
    if (Whole) {
      CHECK(all == before);
    }
  }
  CHECK(failures > 0);
  CHECK_EQ(living, 0);
}
} // namespace

// They only run, because an exception in a constant is an error.
TEST(vector, is_as_before_when_a_copy_fails) {
  const fragile<true> value(7);
  const auto insert_one = [&](auto &all) {
    all.insert(all.begin() + 2, value);
  };
  const auto insert_many = [&](auto &all) {
    all.insert(all.begin() + 2, 3, value);
  };
  const auto insert_row = [&](auto &all) {
    const fragile<true> row[] = {1, 2, 3};
    all.insert(all.begin() + 2, row, row + 3);
  };
  const auto add = [&](auto &all) { all.push_back(value); };
  const auto lengthen = [&](auto &all) { all.resize(9, value); };
  --living;
  for (const hs::size_t room : {5U, 40U}) {
    fails_well<true, true>(room, insert_one);
    fails_well<true, true>(room, insert_many);
    fails_well<true, true>(room, insert_row);
    fails_well<true, true>(room, add);
    fails_well<true, true>(room, lengthen);
  }
  ++living;
}

// A move that can fail isn't used when all elements go to new memory.
TEST(vector, is_as_before_when_growing_fails) {
  fails_well<false, true>(5, [](auto &all) { all.reserve(6); });
  fails_well<false, true>(5, [](auto &all) { all.push_back(all[0]); });
  fails_well<false, true>(5, [](auto &all) { all.emplace_back(7); });
  fails_well<false, true>(6, [](auto &all) { all.shrink_to_fit(); });
}
TEST(vector, stays_usable_when_a_move_fails) {
  fails_well<false, false>(
      40, [](auto &all) { all.insert(all.begin() + 1, 3, all[0]); });
  fails_well<false, false>(40,
                           [](auto &all) { all.emplace(all.begin() + 1, 7); });
}

// A constructor that fails gives everything back.
TEST(vector, that_cant_be_made_leaves_nothing) {
  copies_left = 1000;
  const fragile<true> row[] = {1, 2, 3};
  for (int copies = 0; copies < 3; ++copies) {
    int thrown = 0;
    copies_left = copies;
    try {
      const hs::vector<fragile<true>> all(row, row + 3);
    } catch (int) {
      ++thrown;
    }
    copies_left = copies;
    try {
      const hs::vector<fragile<true>> all(4, row[0]);
    } catch (int) {
      ++thrown;
    }
    CHECK_EQ(thrown, 2);
    CHECK_EQ(living, 3);
  }
}
#endif

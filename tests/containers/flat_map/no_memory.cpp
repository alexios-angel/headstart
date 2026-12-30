// A flat map can sort many elements even if the system has no memory left. It
// only takes longer.
#include "../flats.hpp"

#include <headstart/inplace_vector.hpp>

#include <new>

namespace hs = headstart;

/// Whether those who can do without memory get none.
static bool has_no_memory = false;

// This one counts for the whole program.
void *operator new(std::size_t count, const std::nothrow_t &) noexcept {
  return has_no_memory ? nullptr : ::operator new(count);
}

TEST(flat_map, sorts_without_memory) {
  using row = hs::inplace_vector<int, 60>;
  using map = hs::flat_map<int, int, hs::less<int>, row, row>;
  hs::pair<int, int> more[50];
  for (int i = 0; i < 50; ++i) {
    more[i] = {i * 7 % 50, i};
  }
  for (const bool lacks : {true, false}) {
    map all{{-1, 7}, {50, 50}};
    has_no_memory = lacks;
    all.insert(more, more + 50);
    has_no_memory = false;
    int last = -2;
    for (const auto &[key, value] : all) {
      CHECK_EQ(key, ++last);
      CHECK_EQ(value * 7 % 50, (key + 50) % 50);
    }
    CHECK_EQ(all.size(), 52U);
  }
}

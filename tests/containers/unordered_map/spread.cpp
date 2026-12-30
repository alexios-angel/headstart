// Keys that follow each other in steps, as numbers often do, have to spread
// over the buckets like any others.
#include "../tables.hpp"

namespace hs = headstart;

namespace {
/// How many elements belong into the fullest of all rows of eight buckets,
/// which is what a search has to look at.
template <class C> HEADSTART_CONSTEXPR20 hs::size_t fullest(const C &all) {
  hs::size_t most = 0;
  hs::size_t sum = 0;
  for (hs::size_t i = 0; i < all.bucket_count(); ++i) {
    sum = i % 8 == 0 ? 0 : sum;
    sum += all.bucket_size(i);
    most = most < sum ? sum : most;
  }
  return most;
}
template <class Key>
HEADSTART_CONSTEXPR20 hs::size_t fullest_of(int count, Key step) {
  hs::unordered_set<Key> all;
  Key key = 1;
  for (int i = 0; i < count; ++i) {
    all.insert(key);
    key = static_cast<Key>(key + step);
  }
  CHECK_EQ(static_cast<int>(all.size()), count);
  return fullest(all);
}
} // namespace

CONSTEXPR_20_TEST(unordered_map, spreads_a_few_numbers) {
  for (const int step : {1, 2, 8, 64, 4096, -1}) {
    CHECK(fullest_of(60, step) <= 14);
  }
}
// There are about six for each row. With random numbers, the fullest one has
// about 16. A size_t of 32 bits can't keep all of a larger number, and that
// costs a little: 23 are the most there.
TEST(unordered_map, spreads_many_numbers) {
  constexpr hs::size_t limit = sizeof(hs::size_t) < 8 ? 24 : 20;
  for (const int count : {1000, 3000, 6000, 50000}) {
    for (const int step : {1, 2, 3, 8, 10, 64, 100, 1000, 4096, -1, -64}) {
      CHECK(fullest_of(count, step) <= limit);
    }
    for (int bit = 0; bit < 48; ++bit) {
      CHECK(fullest_of(count, 1ULL << bit) <= limit);
      CHECK(fullest_of(count, 3ULL << bit) <= limit);
    }
    for (const double step : {1.0, 0.5, 3.0, 1024.0, 1e6}) {
      CHECK(fullest_of(count, step) <= limit);
    }
  }
}

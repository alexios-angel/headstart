// Comparisons of whole flat containers.
#include "../flats.hpp"

#include <headstart/compare.hpp>

namespace hs = headstart;

CONSTEXPR_20_TEST(flat_set, compares_all) {
  with_each_flat([](const auto &none) { compares_all(none); });
}
// Not with key_comp().
CONSTEXPR_20_TEST(flat_set, compares_with_less) {
  using down = hs::flat_set<int, hs::greater<int>>;
  is_smaller(down{1, 2}, down{1, 3});
  is_smaller(down{2, 1}, down{2, 1, 0});
}

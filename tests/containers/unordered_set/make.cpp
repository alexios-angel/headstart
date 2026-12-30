// What only a set has. The rest is tested together with unordered_map.
#include "../tables.hpp"

namespace hs = headstart;

CONSTEXPR_20_TEST(unordered_set, finds_its_type) {
  using hash = opposite_hash;
  using equal = hs::equal_to<>;
  using alloc = hs::allocator<int>;
  const int row[] = {1, 2};
  using plain = hs::unordered_set<int>;
  using other = hs::unordered_set<int, hash>;
  is_a<plain>(hs::unordered_set(row, row + 1));
  is_a<plain>(hs::unordered_set(row, row + 1, 9U, alloc()));
  is_a<other>(hs::unordered_set(row, row + 1, 9U, hash(), alloc()));
  is_a<plain>(hs::unordered_set(hs::from_range, row, alloc()));
  is_a<other>(hs::unordered_set(hs::from_range, row, 9U, hash()));
  is_a<plain>(hs::unordered_set({1, 2}));
  is_a<plain>(hs::unordered_set({1, 2}, alloc()));
  is_a<hs::unordered_set<int, hash, equal>>(
      hs::unordered_set({1, 2}, 9U, hash(), equal()));
  const plain source;
  is_a<plain>(hs::unordered_set(source));
  is_a<plain>(hs::unordered_set(source, alloc()));
  using many = hs::unordered_multiset<int>;
  is_a<many>(hs::unordered_multiset(row, row + 1));
  is_a<hs::unordered_multiset<int, hash>>(
      hs::unordered_multiset(row, row + 1, 9U, hash()));
  is_a<many>(hs::unordered_multiset(hs::from_range, row, alloc()));
  is_a<many>(hs::unordered_multiset({1, 2}, 9U));
  is_a<many>(hs::unordered_multiset(many(), alloc()));
}
CONSTEXPR_20_TEST(unordered_set, makes_an_element_only_when_it_has_to) {
  hs::unordered_set<label, hash_of_number, same_number> all;
  makes_an_element_only_when_it_has_to(all);
}

// What adds elements to a table, and what takes them away.
#include "../tables.hpp"

namespace hs = headstart;

CONSTEXPR_20_TEST(unordered_map, adds_elements) {
  with_each_table([](auto &all) { adds_elements(all); });
}
CONSTEXPR_20_TEST(unordered_map, adds_what_becomes_an_element) {
  hs::unordered_map<long, long> all;
  adds_what_becomes_an_element(all);
}
CONSTEXPR_20_TEST(unordered_map, takes_elements_away) {
  with_each_table([](auto &all) {
    takes_elements_away(all);
    takes_a_row_away(all);
  });
}
CONSTEXPR_20_TEST(unordered_map, takes_away_what_passes_a_test) {
  with_each_table([](auto &all) { takes_away_what_passes_a_test(all); });
}
CONSTEXPR_20_TEST(unordered_map, tells_a_key_from_a_place) {
  hs::unordered_set<int, hash_of_number, same_number> all;
  tells_a_key_from_a_place(all);
  takes_out_what_is_a_key_or_a_place(all);
}
CONSTEXPR_20_TEST(unordered_map, takes_a_key_of_its_own) {
  with_each_table([](auto &all) { takes_a_key_of_its_own(all); });
}
CONSTEXPR_20_TEST(unordered_map, never_moves_an_element) {
  with_each_table([](auto &all) { never_moves_an_element(all); });
}

namespace {
/// Takes the elements with this key away one after the other, the first one of
/// them, the last one or one in the middle.
template <class C>
HEADSTART_CONSTEXPR20 void takes_from_a_row(const C &from, int key, int which) {
  C all = from;
  for (auto left = all.count(key); left != 0; --left) {
    auto at = all.find(key);
    for (auto i = which == 0 ? 0 : (left - 1) / (which == 1 ? 1 : 2); i != 0;
         --i) {
      ++at;
    }
    CHECK_EQ(key_of(*at), key);
    all.erase(at);
    CHECK_EQ(all.count(key), left - 1);
    static_cast<void>(digits(all));
  }
  CHECK(!all.contains(key));
}
} // namespace
// Only the first one of equal elements can be found, so another one has to take
// its place when it goes.
CONSTEXPR_20_TEST(unordered_map, keeps_equal_keys_together) {
  const hs::unordered_multiset<int, bad_hash<2>> all{1, 3, 2, 1, 3, 1, 3, 1, 5};
  CHECK_EQ(digits(all), 111123335);
  for (const int key : {1, 2, 3, 5}) {
    for (const int which : {0, 1, 2}) {
      takes_from_a_row(all, key, which);
    }
  }
}

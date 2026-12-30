// Random operations with hashes that are as bad as can be, beside a count for
// each key. A table is slow then, but never wrong.
#include "../tables.hpp"
#include "same.hpp"

namespace hs = headstart;

namespace {
constexpr int keys = 60;

/// Whether a table takes an element whose key is there already.
template <class C>
inline constexpr bool takes_twice =
    hs::is_same_v<decltype(hs::declval<C &>().insert(
                      hs::declval<const typename C::value_type &>())),
                  typename C::iterator>;

/// Numbers that differ only in their highest bits.
struct high_bits {
  constexpr hs::size_t operator()(int key) const {
    return static_cast<hs::size_t>(key) << (sizeof(hs::size_t) * 8 - 6);
  }
};

template <class Table> struct game {
  Table &table;
  int count[keys] = {};
  same::random dice;

  HEADSTART_CONSTEXPR20 void add(int key) {
    const bool is_new = takes_twice<Table> || count[key] == 0;
    const auto size = table.size();
    table.insert(element<Table>(key));
    CHECK_EQ(table.size(), size + (is_new ? 1 : 0));
    count[key] += is_new ? 1 : 0;
  }
  HEADSTART_CONSTEXPR20 void take_one_out(int key) {
    const auto at = table.find(key);
    CHECK_EQ(at == table.end(), count[key] == 0);
    if (at != table.end()) {
      table.erase(at);
      --count[key];
    }
  }
  /// Its node comes back to the same table.
  HEADSTART_CONSTEXPR20 void take_out_and_in(int key) {
    auto node = table.extract(key);
    CHECK_EQ(node.empty(), count[key] == 0);
    table.insert(static_cast<decltype(node) &&>(node));
  }
  /// All elements go to a table with other buckets, and some are there already.
  HEADSTART_CONSTEXPR20 void move_all(int key) {
    Table other(dice.below(100));
    other.insert(element<Table>(key));
    other.merge(table);
    table.swap(other);
    CHECK_EQ(other.size(), !takes_twice<Table> && count[key] != 0 ? 1U : 0U);
    count[key] += takes_twice<Table> || count[key] == 0 ? 1 : 0;
  }

  HEADSTART_CONSTEXPR20 void move() {
    const int key = static_cast<int>(dice.below(keys));
    switch (dice.below(20)) {
    case 0:
      return move_all(key);
    case 1:
      return table.rehash(dice.below(200));
    case 2:
    case 3:
      return take_out_and_in(key);
    case 4:
    case 5:
    case 6:
      return take_one_out(key);
    case 7:
    case 8:
    case 9:
      CHECK_EQ(table.erase(key), static_cast<hs::size_t>(count[key]));
      count[key] = 0;
      return;
    default:
      return add(key);
    }
  }

  /// Whether each key is there as often as it should be, those that are equal
  /// side by side, and all in the buckets.
  HEADSTART_CONSTEXPR20 void look() const {
    int seen[keys] = {};
    int before = -1;
    for (const auto &one : table) {
      const int key = key_of(one);
      CHECK(key == before || seen[key] == 0);
      ++seen[key];
      before = key;
    }
    for (int key = 0; key < keys; ++key) {
      CHECK_EQ(seen[key], count[key]);
      CHECK_EQ(table.count(key), static_cast<hs::size_t>(count[key]));
    }
    hs::size_t in_buckets = 0;
    for (hs::size_t i = 0; i < table.bucket_count(); ++i) {
      in_buckets += table.bucket_size(i);
    }
    CHECK_EQ(in_buckets, table.size());
  }
};

template <class Table>
HEADSTART_CONSTEXPR20 void plays(unsigned number, int moves) {
  Table table;
  game<Table> one{table, {}, same::random(number)};
  for (int i = 1; i <= moves; ++i) {
    one.move();
    if (i % 16 == 0) {
      one.look();
    }
  }
}
template <class Hash>
HEADSTART_CONSTEXPR20 void plays_with(unsigned games, int moves) {
  for (unsigned number = 0; number < games; ++number) {
    plays<hs::unordered_map<int, int, Hash>>(number, moves);
    plays<hs::unordered_multimap<int, int, Hash>>(number, moves);
    plays<hs::unordered_set<int, Hash>>(number, moves);
    plays<hs::unordered_multiset<int, Hash>>(number, moves);
  }
}
} // namespace

CONSTEXPR_20_TEST(unordered_map, plays_with_one_number_for_all_keys) {
  plays_with<bad_hash<1>>(1, 48);
}
TEST(unordered_map, plays_with_any_hash) {
  plays_with<bad_hash<1>>(10, 800);
  plays_with<bad_hash<2>>(10, 800);
  plays_with<bad_hash<9>>(10, 800);
  plays_with<high_bits>(10, 800);
}

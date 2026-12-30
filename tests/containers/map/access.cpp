// The functions that find a value by its key, and make it if there is none.
#include "../trees.hpp"

#include <headstart/stdexcept.hpp>

namespace hs = headstart;

CONSTEXPR_20_TEST(map, index_makes_what_is_missing) {
  hs::map<int, int> all;
  all[3] = 30;
  CHECK_EQ(all[3], 30);
  CHECK_EQ(all[4], 0);
  ++all[4];
  const int key = 4;
  ++all[key];
  CHECK_EQ(all[4], 2);
  CHECK_EQ(all.size(), 2U);
}
CONSTEXPR_20_TEST(map, at_finds_what_is_there) {
  hs::map<int, int> all{{1, 10}, {2, 20}};
  all.at(1) = 11;
  const hs::map<int, int> &same = all;
  CHECK_EQ(same.at(1), 11);
  CHECK_EQ(same.at(2), 20);
}
#if HEADSTART_EXCEPTIONS
// It only runs, because an exception in a constant is an error.
TEST(map, at_throws_if_nothing_is_there) {
  hs::map<int, int> all{{1, 10}};
  const hs::map<int, int> &same = all;
  int caught = 0;
  for (int i = 0; i < 2; ++i) {
    try {
      static_cast<void>(i == 0 ? all.at(2) : same.at(0));
    } catch (const hs::out_of_range &) {
      ++caught;
    }
  }
  CHECK_EQ(caught, 2);
}
#endif

namespace {
/// Can only be moved, and tells how often it was.
struct ticket {
  int number;
  int moves = 0;
  constexpr explicit ticket(int of) : number(of) {}
  ticket(const ticket &) = delete;
  ticket &operator=(const ticket &) = delete;
  constexpr ticket(ticket &&other) noexcept
      : number(other.number), moves(other.moves + 1) {
    other.number = -1;
  }
  constexpr ticket &operator=(ticket &&other) noexcept {
    number = other.number;
    moves = other.moves + 1;
    other.number = -1;
    return *this;
  }
  ~ticket() = default;
  friend constexpr bool operator<(const ticket &a, const ticket &b) {
    return a.number < b.number;
  }
};
} // namespace

CONSTEXPR_20_TEST(map, try_emplace_keeps_what_it_does_not_need) {
  hs::map<ticket, ticket> all;
  ticket key(1);
  ticket value(10);
  CHECK(all.try_emplace(static_cast<ticket &&>(key),
                        static_cast<ticket &&>(value))
            .second);
  CHECK_EQ(key.number, -1);
  CHECK_EQ(value.number, -1);
  CHECK_EQ(all.begin()->first.moves, 1);
  CHECK_EQ(all.begin()->second.moves, 1);

  key.number = 1;
  value.number = 20;
  const auto again = all.try_emplace(static_cast<ticket &&>(key),
                                     static_cast<ticket &&>(value));
  CHECK(!again.second);
  CHECK(again.first == all.begin());
  CHECK_EQ(key.number, 1);
  CHECK_EQ(value.number, 20);
  CHECK_EQ(again.first->second.number, 10);

  // The value is made in its place, of what it needs.
  key.number = 2;
  CHECK_EQ(all.try_emplace(static_cast<ticket &&>(key), 5).first->second.moves,
           0);
  key.number = 0;
  const auto first =
      all.try_emplace(all.begin(), static_cast<ticket &&>(key), 6);
  CHECK(first == all.begin());
  hs::map<int, int> numbers;
  const int three = 3;
  CHECK_EQ(numbers.try_emplace(three).first->second, 0);
  CHECK_EQ(numbers.try_emplace(numbers.end(), three, 4)->second, 0);
  CHECK_EQ(numbers.try_emplace(numbers.end(), 5, 4)->second, 4);
}

CONSTEXPR_20_TEST(map, insert_or_assign_does_one_of_both) {
  hs::map<int, int> all;
  const int key = 1;
  CHECK(all.insert_or_assign(key, 10).second);
  CHECK(!all.insert_or_assign(key, 11).second);
  CHECK(!all.insert_or_assign(1, 12).second);
  CHECK_EQ(all.at(1), 12);
  CHECK_EQ(all.insert_or_assign(all.end(), key, 13)->second, 13);
  CHECK_EQ(all.insert_or_assign(all.end(), 2, 20)->second, 20);
  CHECK_EQ(all.size(), 2U);

  hs::map<ticket, ticket> tickets;
  tickets.insert_or_assign(ticket(1), ticket(10));
  tickets.insert_or_assign(ticket(1), ticket(11));
  CHECK_EQ(tickets.begin()->second.number, 11);
  CHECK_EQ(tickets.begin()->second.moves, 1);
}

// Since C++26 all of them take what the comparison takes.
CONSTEXPR_20_TEST(map, makes_a_key_only_when_it_has_to) {
  int made = 0;
  hs::map<label, int, hs::less<>> all;
  const ask one{1, &made};
  all[one] = 10;
  CHECK_EQ(made, 1);
  all[one] = 11;
  all[ask{1, &made}] += 1;
  CHECK_EQ(all.at(1), 12);
  CHECK(!all.try_emplace(one, 5).second);
  CHECK(!all.insert_or_assign(one, 13).second);
  CHECK(all.try_emplace(all.end(), one, 5) == all.begin());
  CHECK(all.insert_or_assign(all.end(), one, 14) == all.begin());
  CHECK_EQ(made, 1);
  CHECK(all.try_emplace(ask{2, &made}, 20).second);
  CHECK(all.insert_or_assign(ask{3, &made}, 30).second);
  CHECK_EQ(made, 3);
  const auto &same = all;
  CHECK_EQ(same.at(one), 14);
  CHECK_EQ(same.at(ask{3, &made}), 30);
  CHECK_EQ(made, 3);
}

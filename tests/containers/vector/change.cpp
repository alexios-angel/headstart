#include "check.hpp"

#include <headstart/vector.hpp>

namespace hs = headstart;

CONSTEXPR_20_TEST(vector, grows_at_its_end) {
  hs::vector<int> all;
  for (int i = 0; i < 100; ++i) {
    if (i % 2 == 0) {
      all.push_back(i);
    } else {
      CHECK_EQ(all.emplace_back(i), i);
    }
    CHECK_EQ(all.size(), static_cast<hs::size_t>(i) + 1);
    CHECK_EQ(all.back(), i);
    CHECK_EQ(all.front(), 0);
  }
  for (int i = 0; i < 100; ++i) {
    CHECK_EQ(all[static_cast<hs::size_t>(i)], i);
  }
  all.pop_back();
  CHECK_EQ(all.back(), 98);
}

CONSTEXPR_20_TEST(vector, inserts) {
  hs::vector<int> all{1, 5};
  const int seven = 7;
  // The place that a function gives, as a number.
  const auto number = [&](auto at) { return at - all.begin(); };
  CHECK_EQ(number(all.insert(all.begin() + 1, 2)), 1);
  CHECK_EQ(number(all.insert(all.begin() + 2, {3, 4})), 2);
  CHECK_EQ(number(all.insert(all.end(), seven)), 5);
  CHECK_EQ(number(all.insert(all.begin(), 2, 0)), 0);
  CHECK(all == hs::vector<int>{0, 0, 1, 2, 3, 4, 5, 7});
  CHECK_EQ(number(all.insert(all.begin() + 3, 0, 9)), 3);
  CHECK_EQ(number(all.insert(all.begin() + 3, &seven, &seven)), 3);
  CHECK_EQ(number(all.emplace(all.begin() + 7, 6)), 7);
  CHECK(all == hs::vector<int>{0, 0, 1, 2, 3, 4, 5, 6, 7});
}

// Some nines between the numbers from 1 to 6.
HEADSTART_CONSTEXPR20 void check_nines(const hs::vector<int> &all, int place,
                                       int count) {
  CHECK_EQ(all.size(), static_cast<hs::size_t>(6 + count));
  for (int i = 0; i < 6 + count; ++i) {
    const int expected = i < place           ? i + 1
                         : i < place + count ? 9
                                             : i + 1 - count;
    CHECK_EQ(all[static_cast<hs::size_t>(i)], expected);
  }
}
// Every place, with room and without.
CONSTEXPR_20_TEST(vector, inserts_anywhere) {
  for (int i = 0; i < 7 * 5; ++i) {
    const int place = i % 7;
    const int count = i / 7;
    for (const hs::size_t room : {hs::size_t{0}, hs::size_t{40}}) {
      hs::vector<int> all{1, 2, 3, 4, 5, 6};
      all.shrink_to_fit();
      all.reserve(room);
      const int *const at =
          all.insert(all.begin() + place, static_cast<hs::size_t>(count), 9);
      CHECK(at == all.begin() + place);
      check_nines(all, place, count);
    }
  }
}

CONSTEXPR_20_TEST(vector, takes_away) {
  hs::vector<int> all{0, 1, 2, 3, 4, 5, 6, 7};
  const auto number = [&](auto at) { return at - all.begin(); };
  CHECK_EQ(number(all.erase(all.begin())), 0);
  CHECK_EQ(number(all.erase(all.end() - 1)), 6);
  CHECK_EQ(number(all.erase(all.begin() + 1, all.begin() + 3)), 1);
  CHECK(all == hs::vector<int>{1, 4, 5, 6});
  CHECK_EQ(number(all.erase(all.begin(), all.begin())), 0);
  CHECK_EQ(all.size(), 4U);
  CHECK_EQ(hs::erase(all, 5), 1U);
  CHECK_EQ(hs::erase_if(all, [](int i) { return i > 3; }), 2U);
  CHECK(all == hs::vector<int>{1});
  all.clear();
  CHECK(all.empty());
  CHECK(all.capacity() >= 8U);
}

CONSTEXPR_20_TEST(vector, changes_its_size) {
  hs::vector<int> all{1, 2, 3};
  all.resize(5);
  CHECK(all == hs::vector<int>{1, 2, 3, 0, 0});
  all.resize(6, 4);
  CHECK(all == hs::vector<int>{1, 2, 3, 0, 0, 4});
  all.resize(2);
  CHECK(all == hs::vector<int>{1, 2});
  all.resize(1, 9);
  CHECK(all == hs::vector<int>{1});
  all.resize(1);
  CHECK(all == hs::vector<int>{1});
}

CONSTEXPR_20_TEST(vector, takes_other_elements) {
  const int numbers[] = {5, 6, 7, 8, 9};
  hs::vector<int> all{1, 2, 3};
  all.assign(numbers, numbers + 2);
  CHECK(all == hs::vector<int>{5, 6});
  all.assign(numbers, numbers + 5);
  CHECK(all == hs::vector<int>{5, 6, 7, 8, 9});
  all.assign(2, 4);
  CHECK(all == hs::vector<int>{4, 4});
  all.assign(30, 1);
  CHECK(all == hs::vector<int>(30, 1));
  all.assign({3, 2, 1});
  CHECK(all == hs::vector<int>{3, 2, 1});
  all.assign(5, 8);
  CHECK(all == hs::vector<int>{8, 8, 8, 8, 8});
}

CONSTEXPR_20_TEST(vector, takes_ranges) {
  const short numbers[] = {5, 6, 7};
  hs::vector<int> all{1};
  all.append_range(numbers);
  CHECK(all == hs::vector<int>{1, 5, 6, 7});
  const int *const at = all.insert_range(all.begin() + 1, numbers);
  CHECK(at == all.begin() + 1);
  CHECK(all == hs::vector<int>{1, 5, 6, 7, 5, 6, 7});
  all.assign_range(numbers);
  CHECK(all == hs::vector<int>{5, 6, 7});
}

// Its own elements are arguments like others, although they may have to move.
CONSTEXPR_20_TEST(vector, takes_its_own_elements) {
  using row = hs::vector<int>;
  for (const hs::size_t room : {hs::size_t{0}, hs::size_t{40}}) {
    hs::vector<row> all{{1}, {2}, {3}};
    all.shrink_to_fit();
    all.reserve(room);
    all.push_back(all[0]);
    all.emplace_back(all[1]);
    all.insert(all.begin(), all[2]);
    all.insert(all.begin() + 1, 2, all[3]);
    all.emplace(all.begin() + 1, all.back());
    CHECK(all == hs::vector<row>{{3}, {2}, {3}, {3}, {1}, {2}, {3}, {1}, {2}});
    all.assign(all.size() + 1, all[4]);
    CHECK_EQ(all.size(), 10U);
    all.shrink_to_fit(); // The next one goes to the end of a new block.
    const row *const at = all.emplace(all.end(), all[0]);
    CHECK(at == all.end() - 1);
    CHECK(all.back() == all[9]);
    all.assign(3, all[9]);
    CHECK(all == hs::vector<row>(3, row{1}));
  }
}

CONSTEXPR_20_TEST(vector, exchanges_all_elements) {
  hs::vector<int> a{1, 2};
  hs::vector<int> b{3};
  const int *const place = a.data();
  a.swap(b);
  CHECK(b.data() == place);
  swap(a, b);
  CHECK(a.data() == place);
  hs::swap(a, b);
  CHECK(a == hs::vector<int>{3});
  CHECK(b == hs::vector<int>{1, 2});
  static_assert(noexcept(a.swap(b)));
  static_assert(noexcept(swap(a, b)));
}

CONSTEXPR_20_TEST(vector, walks_both_ways) {
  hs::vector<int> all{1, 2, 3};
  int digits = 0;
  for (const int i : all) {
    digits = digits * 10 + i;
  }
  for (auto it = all.crbegin(); it != all.crend(); ++it) {
    digits = digits * 10 + *it;
  }
  CHECK_EQ(digits, 123321);
  *all.rbegin() = 9;
  *(all.rend() - 1) = 8;
  CHECK(all == hs::vector<int>{8, 2, 9});
  CHECK(all.cend() - all.cbegin() == 3);
}

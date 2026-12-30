// The buckets, and how many elements there may be for each.
#include "../tables.hpp"
#include "same.hpp"

namespace hs = headstart;

namespace {
/// Whether there are few enough elements for the buckets.
template <class C> HEADSTART_CONSTEXPR20 bool has_room(const C &all) {
  return all.load_factor() <= all.max_load_factor() &&
         all.load_factor() * static_cast<float>(all.bucket_count()) ==
             static_cast<float>(all.size());
}
} // namespace

CONSTEXPR_20_TEST(unordered_map, walks_through_a_bucket) {
  // All of them are in the same one, some behind a full group.
  hs::unordered_multimap<int, int, bad_hash<1>> all;
  for (int i = 0; i < 10; ++i) {
    all.insert({i, 1});
  }
  all.insert({7, 1});
  const hs::size_t number = all.bucket(7);
  CHECK_EQ(all.bucket_size(number), 11U);
  CHECK_EQ(all.bucket_size(number == 0 ? 1 : 0), 0U);
  CHECK(all.max_bucket_count() >= all.bucket_count());
  for (auto at = all.begin(number); at != all.end(number); at++) {
    at->second = 2;
  }
  const auto &same = all;
  int sum = 0;
  for (auto at = same.begin(number); at != same.end(number); ++at) {
    sum += (*at).second;
  }
  CHECK_EQ(sum, 22);
  hs::unordered_multimap<int, int, bad_hash<1>>::const_local_iterator at =
      all.begin(number);
  CHECK(at == all.cbegin(number));
  CHECK(at++ == same.begin(number));
  CHECK(at != all.cbegin(number));
  CHECK(all.begin(number) != all.end(number));
  CHECK(all.cend(number) == same.end(number));
  at = decltype(at)();
}

CONSTEXPR_20_TEST(unordered_map, has_room_for_what_comes) {
  with_each_table([](auto &all) {
    using table = hs::remove_cvref_t<decltype(all)>;
    for (int i = 0; i < 30; ++i) {
      all.insert(element<table>(i / 2));
      CHECK(has_room(all));
    }
    all.max_load_factor(0.125F);
    all.insert(element<table>(20));
    CHECK(has_room(all));
    CHECK_EQ(all.max_load_factor(), 0.125F);
    // What isn't in the way any more counts again.
    all.max_load_factor(0.01F);
    all.max_load_factor(8);
    const hs::size_t buckets = all.bucket_count();
    all.insert(element<table>(300));
    CHECK_EQ(all.bucket_count(), buckets);
    for (int i = 0; i < 300; ++i) {
      all.insert(element<table>(i));
    }
    CHECK(has_room(all));
    for (int i = 0; i < 300; ++i) {
      CHECK(all.contains(i));
    }
  });
}
CONSTEXPR_20_TEST(unordered_map, makes_buckets_when_asked) {
  with_each_table([](auto &all) {
    using table = hs::remove_cvref_t<decltype(all)>;
    all.insert({element<table>(1), element<table>(2), element<table>(3)});
    const auto *const place = &*all.find(2);
    all.rehash(100);
    const hs::size_t many = all.bucket_count();
    CHECK(many >= 100);
    CHECK(&*all.find(2) == place);
    CHECK_EQ(digits(all), 123);
    all.rehash(0);
    CHECK(all.bucket_count() < many);
    CHECK_EQ(digits(all), 123);
    all.clear();
    CHECK(all.bucket_count() > 0);
    CHECK_EQ(digits(all), 0);
    all.rehash(0);
    CHECK_EQ(all.bucket_count(), 0U);
    all.insert(element<table>(4));
    CHECK_EQ(digits(all), 4);
  });
}
// No new buckets are needed before there are more elements than one said.
CONSTEXPR_20_TEST(unordered_map, keeps_its_buckets_after_reserve) {
  for (const int count : {1, 7, 8, 12, 13, 30}) {
    hs::unordered_set<int> all;
    all.reserve(static_cast<hs::size_t>(count));
    const hs::size_t buckets = all.bucket_count();
    for (int i = 0; i < count; ++i) {
      all.insert(i * 64);
    }
    CHECK_EQ(all.bucket_count(), buckets);
    all.reserve(1);
    CHECK_EQ(all.bucket_count(), buckets);
  }
}
// The places of elements that went are used again, wherever they were.
CONSTEXPR_20_TEST(unordered_map, needs_no_more_buckets_for_a_queue) {
  hs::unordered_set<int> all;
  for (int i = 0; i < 300; ++i) {
    all.insert(i);
    all.erase(i - 10);
    CHECK(!all.contains(i - 10));
    CHECK(!all.contains(i + 1));
  }
  CHECK_EQ(all.size(), 10U);
  CHECK(all.bucket_count() <= 32);
}
TEST(unordered_map, needs_no_more_buckets_for_a_long_queue) {
  hs::unordered_multiset<int, bad_hash<100>> all;
  for (int i = 0; i < 100000; ++i) {
    all.insert(i / 3);
    if (i >= 900) {
      all.erase(all.find((i - 900) / 3));
    }
    CHECK(!all.contains(i / 3 + 1));
  }
  CHECK_EQ(all.size(), 900U);
  CHECK(all.bucket_count() <= 4096);
}

namespace {
struct counts_looks {
  int *looks;
  bool operator()(unsigned a, unsigned b) const {
    ++*looks;
    return a == b;
  }
};
} // namespace

// An element that went past a full group leaves a mark there. If the marks
// stayed for ever, a search would soon go through the whole table.
TEST(unordered_map, looks_at_few_elements_after_many_have_gone) {
  int looks = 0;
  hs::unordered_set<unsigned, hs::hash<unsigned>, counts_looks> all(
      0, hs::hash<unsigned>(), counts_looks{&looks});
  constexpr unsigned most = 1U << 31U;
  same::random dice(1);
  unsigned last[1000] = {};
  for (int i = 0; i < 100000; ++i) {
    all.erase(last[i % 1000]);
    last[i % 1000] = dice.below(most);
    all.insert(last[i % 1000]);
  }
  looks = 0;
  for (unsigned i = 0; i < 1000; ++i) {
    CHECK(!all.contains(most + i));
  }
  CHECK(looks < 500);
}

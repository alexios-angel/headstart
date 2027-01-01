// A shared_ptr that several threads use: what is there before a change, and
// who ends the object that nobody owns any more.
#include "../../threads/together.hpp"
#include "check.hpp"

#include <headstart/memory.hpp>

namespace {

using owner = headstart::shared_ptr<int>;
constexpr headstart::memory_order seq_cst = headstart::memory_order::seq_cst;

} // namespace

CONSTEXPR_20_TEST(memory, atomic_owner) {
  headstart::atomic<owner> place;
  CHECK(!place.is_lock_free() && !place.is_always_lock_free);
  CHECK(place.load() == nullptr);
  const owner one = headstart::make_shared<int>(1);
  place.store(one);
  CHECK_EQ(one.use_count(), 2);
  const owner two = headstart::make_shared<int>(2);
  const owner before = place.exchange(two, headstart::memory_order::acq_rel);
  CHECK(before == one);
  CHECK_EQ(*static_cast<owner>(place), 2);
  place = nullptr;
  CHECK_EQ(two.use_count(), 1);
  const headstart::atomic<owner> from_nothing = nullptr;
  CHECK(from_nothing.load(headstart::memory_order::acquire) == nullptr);
  const headstart::atomic<owner> filled(one);
  CHECK_EQ(*filled.load(), 1);
}

CONSTEXPR_20_TEST(memory, atomic_owner_compares) {
  const owner one = headstart::make_shared<int>(1);
  const owner two = headstart::make_shared<int>(2);
  headstart::atomic<owner> place = one;
  owner expected = two;
  CHECK(!place.compare_exchange_strong(expected, nullptr));
  CHECK(expected == one); // now it knows what is there
  CHECK(place.compare_exchange_weak(expected, two));
  CHECK_EQ(*place.load(), 2);
  // The same address isn't enough: it has to be the same owner.
  owner no_owner(owner(), two.get());
  CHECK(!place.compare_exchange_strong(no_owner, one));
  CHECK_EQ(no_owner.use_count(), 3); // two, place and itself
}

CONSTEXPR_20_TEST(memory, atomic_watcher) {
  const owner one = headstart::make_shared<int>(1);
  headstart::atomic<headstart::weak_ptr<int>> place;
  CHECK(place.load().expired());
  place = headstart::weak_ptr<int>(one);
  CHECK_EQ(*place.load().lock(), 1);
  CHECK_EQ(one.use_count(), 1);
  headstart::weak_ptr<int> expected(one);
  CHECK(place.compare_exchange_strong(expected, headstart::weak_ptr<int>()));
  CHECK(place.load().expired());
  place.wait(expected); // it is another one, so this doesn't wait
  place.notify_one();
  place.notify_all();
}

CONSTEXPR_20_TEST(memory, plain_owner_as_atomic) {
  owner place;
  CHECK(!headstart::atomic_is_lock_free(&place));
  const owner one = headstart::make_shared<int>(1);
  const owner two = headstart::make_shared<int>(2);
  headstart::atomic_store(&place, one);
  CHECK(headstart::atomic_load(&place) == one);
  headstart::atomic_store_explicit(&place, two, seq_cst);
  CHECK(headstart::atomic_load_explicit(&place, seq_cst) == two);
  CHECK(headstart::atomic_exchange(&place, one) == two);
  CHECK(headstart::atomic_exchange_explicit(&place, two, seq_cst) == one);
  owner expected = one;
  CHECK(!headstart::atomic_compare_exchange_strong(&place, &expected, one));
  CHECK(expected == two);
  CHECK(headstart::atomic_compare_exchange_weak(&place, &expected, one));
  expected = one;
  CHECK(headstart::atomic_compare_exchange_strong_explicit(
      &place, &expected, two, seq_cst, seq_cst));
  expected = two;
  CHECK(headstart::atomic_compare_exchange_weak_explicit(
      &place, &expected, nullptr, seq_cst, seq_cst));
  CHECK(place == nullptr);
  CHECK_EQ(one.use_count(), 1);
}

namespace {

/// Counts how many of its objects there are, and looks at an atomic in the end.
struct looks_back {
  explicit looks_back(headstart::atomic<headstart::shared_ptr<looks_back>> &to)
      : place(to) {
    ++alive;
  }
  looks_back(const looks_back &) = delete;
  looks_back &operator=(const looks_back &) = delete;
  ~looks_back() {
    --alive;
    static_cast<void>(place.load()); // would wait for ever inside of the lock
  }
  headstart::atomic<headstart::shared_ptr<looks_back>> &place;
  static int alive;
};
int looks_back::alive = 0;

} // namespace

TEST(memory, old_object_ends_outside_of_the_lock) {
  headstart::atomic<headstart::shared_ptr<looks_back>> place;
  place = headstart::make_shared<looks_back>(place);
  place = headstart::make_shared<looks_back>(place);
  CHECK_EQ(looks_back::alive, 1);
  headstart::shared_ptr<looks_back> nothing;
  CHECK(!place.compare_exchange_strong(
      nothing, headstart::make_shared<looks_back>(place)));
  nothing = nullptr;
  CHECK_EQ(looks_back::alive, 1);
  place = nullptr;
  CHECK_EQ(looks_back::alive, 0);
}

namespace {

/// Only remembers whether it is locked.
struct watched_lock {
  bool &locked;
  template <class Act>
  HEADSTART_CONSTEXPR20 void operator()(const Act &act) const {
    locked = true;
    act();
    locked = false;
  }
};
struct guest {
  HEADSTART_CONSTEXPR20 guest(const bool &lock, bool &answer)
      : locked(lock), ended_inside(answer) {}
  guest(const guest &) = delete;
  guest &operator=(const guest &) = delete;
  HEADSTART_CONSTEXPR20 ~guest() { ended_inside = ended_inside || locked; }
  const bool &locked;
  bool &ended_inside;
};
HEADSTART_CONSTEXPR20 bool ends_inside(bool fits) {
  bool locked = false;
  bool inside = false;
  {
    auto place = headstart::make_shared<guest>(locked, inside);
    auto expected = fits ? place : nullptr;
    auto next = headstart::make_shared<guest>(locked, inside);
    CHECK_EQ(headstart::detail::compare_exchange_owner(place, expected, next,
                                                       watched_lock{locked}),
             fits);
  }
  return inside;
}

} // namespace

CONSTEXPR_20_TEST(memory, unneeded_object_ends_outside_of_the_lock) {
  CHECK(!ends_inside(true));
  CHECK(!ends_inside(false));
}

namespace {
/// Adds 1 to both numbers, each time with a new object.
void count_up(headstart::atomic<owner> &place, owner &plain, int times) {
  for (; times != 0; --times) {
    owner seen = place.load();
    while (!place.compare_exchange_weak(
        seen, headstart::make_shared<int>(*seen + 1))) {
    }
    seen = headstart::atomic_load(&plain);
    while (!headstart::atomic_compare_exchange_weak(
        &plain, &seen, headstart::make_shared<int>(*seen + 1))) {
    }
  }
}
} // namespace

TEST(memory, owner_between_threads) {
  headstart::atomic<owner> place = headstart::make_shared<int>(0);
  owner plain = headstart::make_shared<int>(0);
  check::together(4, "a number that four threads count up",
                  [&](int) { count_up(place, plain, 500); });
  CHECK_EQ(*place.load(), 2000); // no step was lost
  CHECK_EQ(*plain, 2000);
  CHECK_EQ(plain.use_count(), 1);
}

TEST(memory, owner_wakes_who_waits) {
  headstart::atomic<owner> place;
  int found = 0;
  check::together(2, "an owner that another thread brings", [&](int number) {
    if (number == 0) {
      place.wait(nullptr);
      found = *place.load();
    } else {
      place = headstart::make_shared<int>(5);
      place.notify_one();
    }
  });
  CHECK_EQ(found, 5);
}

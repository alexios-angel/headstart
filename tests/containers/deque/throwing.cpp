// What is left when an element or its memory can't be made.
#include "../nodes.hpp"
#include "../pages.hpp"

namespace hs = headstart;

#if HEADSTART_EXCEPTIONS
namespace {
/// Eight of them fill a page. A copy can fail, and a move as well if it isn't
/// quiet.
template <bool Quiet> struct alignas(128) wide : fragile {
  using fragile::fragile;
  wide(const wide &) = default;
  wide(wide &&other) noexcept(Quiet) : fragile(other.value) { may_fail(); }
  wide &operator=(const wide &) = default;
  wide &operator=(wide &&other) noexcept(Quiet) {
    may_fail();
    value = other.value;
    return *this;
  }
  static void may_fail() noexcept(Quiet) {
    if constexpr (!Quiet) {
      use_up(copies_left);
    }
  }
  PADDED
};
template <bool Quiet> using wides = hs::deque<wide<Quiet>>;

/// The numbers from 1 to 20, which are on four pages.
template <bool Quiet> wides<Quiet> make_twenty() {
  wides<Quiet> all;
  for (int i = 11; i <= 20; ++i) {
    all.emplace_back(i);
  }
  for (int i = 10; i >= 1; --i) {
    all.emplace_front(i);
  }
  return all;
}
/// Whether an action that fails at some copy leaves everything as it was. Says
/// how many copies can fail.
template <bool Quiet, class Action> int leaves_all(Action action) {
  return fails_well(make_twenty<Quiet>, action,
                    [](const wides<Quiet> &all, int living) {
                      CHECK_EQ(all.size(), 20U);
                      CHECK_EQ(fragile::living, living);
                      int number = 0;
                      for (const auto &one : all) {
                        CHECK_EQ(one.value, ++number);
                      }
                    });
}
/// Whether all elements live, although they may be others.
template <bool Quiet, class Action> int stays_usable(Action action) {
  return fails_well(make_twenty<Quiet>, action,
                    [](wides<Quiet> &all, int /*living*/) {
                      CHECK_EQ(static_cast<int>(all.size()), fragile::living);
                      all.emplace_back(1);
                      all.emplace_front(1);
                      CHECK_EQ(static_cast<int>(all.size()), fragile::living);
                    });
}
} // namespace

// They only run, because an exception in a constant is an error.
TEST(deque, is_as_before_when_a_copy_fails) {
  const auto at_the_end = [](auto &all) { all.push_back(all.front()); };
  const auto in_front = [](auto &all) { all.push_front(all.back()); };
  const auto longer = [](auto &all) { all.resize(40, all[3]); };
  CHECK_EQ(leaves_all<true>(at_the_end), 1);
  CHECK_EQ(leaves_all<false>(at_the_end), 1);
  CHECK_EQ(leaves_all<true>(in_front), 1);
  CHECK_EQ(leaves_all<false>(in_front), 1);
  CHECK_EQ(leaves_all<true>(longer), 20);
  CHECK_EQ(leaves_all<false>(longer), 20);
}
// Those that made way go back.
TEST(deque, is_as_before_when_a_copy_in_the_middle_fails) {
  for (const int place : {1, 5, 10, 15, 19}) {
    CHECK_EQ(leaves_all<true>(
                 [=](auto &all) { all.insert(all.begin() + place, all[2]); }),
             1);
    CHECK_EQ(leaves_all<true>([=](auto &all) {
               all.insert(all.begin() + place, 20, all[2]);
             }),
             21);
  }
}
TEST(deque, stays_usable_when_a_move_fails) {
  for (const int place : {0, 1, 5, 10, 15, 19, 20}) {
    // Nothing makes way at the ends.
    const int moves = place % 20 == 0 ? 0 : 1;
    CHECK(stays_usable<false>([=](auto &all) {
            all.insert(all.begin() + place, 3, all[2]);
          }) >= 3 + moves);
    CHECK(stays_usable<false>([=](auto &all) {
            all.emplace(all.begin() + place, 7);
          }) >= moves);
  }
  CHECK_EQ(stays_usable<false>(
               [](auto &all) { all.erase(all.begin() + 3, all.begin() + 5); }),
           3);
  CHECK_EQ(stays_usable<false>(
               [](auto &all) { all.erase(all.end() - 5, all.end() - 3); }),
           3);
}

// A constructor that fails gives everything back.
TEST(deque, that_cant_be_made_leaves_nothing) {
  const auto none = [] { return 0; };
  const auto nothing = [](int, int) {};
  CHECK_EQ(fails_well(
               none,
               [](int) {
                 const wides<true> all = make_twenty<true>();
                 const wides<true> copy(all);
               },
               nothing),
           20);
  CHECK_EQ(fails_well(
               none,
               [](int) {
                 const wide<true> one(1);
                 const wides<true> all(12, one);
               },
               nothing),
           12);
}

namespace {
/// An allocator that has only so many blocks to give.
template <class T> struct poor_allocator {
  using value_type = T;
  int *left;

  explicit poor_allocator(int &blocks) : left(&blocks) {}
  template <class U>
  poor_allocator(const poor_allocator<U> &other) : left(other.left) {}
  [[nodiscard]] T *allocate(hs::size_t count) {
    if (*left == 0) {
      throw no_memory();
    }
    --*left;
    return hs::allocator<T>().allocate(count);
  }
  void deallocate(T *place, hs::size_t count) {
    hs::allocator<T>().deallocate(place, count);
  }
  friend bool operator==(const poor_allocator &a, const poor_allocator &b) {
    return a.left == b.left;
  }
  friend bool operator!=(const poor_allocator &a, const poor_allocator &b) {
    return a.left != b.left;
  }
};

/// Lets an action fail at each block that it asks for. It must have no effect
/// then, and has to work as soon as there is memory.
template <class Action> int lacks_memory(int elements, Action action) {
  int blocks = 0;
  for (bool failed = true; failed; ++blocks) {
    int left = 100;
    hs::deque<large, poor_allocator<large>> all{poor_allocator<large>(left)};
    for (int i = 0; i < elements; ++i) {
      all.push_back(i);
    }
    const auto before = all;
    left = blocks;
    failed = false;
    try {
      action(all);
    } catch (const no_memory &) {
      failed = true;
    }
    left = 100;
    if (failed) {
      CHECK(all == before);
      action(all);
    }
    CHECK(all.size() > before.size());
  }
  return blocks - 1;
}
} // namespace

TEST(deque, is_as_before_without_memory) {
  for (const int elements : {0, 7, 8, 30}) {
    lacks_memory(elements, [](auto &all) { all.push_back(1); });
    lacks_memory(elements, [](auto &all) { all.push_front(1); });
    CHECK(lacks_memory(elements, [](auto &all) {
            all.insert(all.begin() + (all.end() - all.begin()) / 2, 40, 1);
          }) >= 5);
    CHECK(lacks_memory(elements, [](auto &all) { all.resize(80); }) >= 5);
  }
  CHECK_EQ(lacks_memory(0, [](auto &all) { all.push_back(1); }), 2);
  CHECK_EQ(lacks_memory(8, [](auto &all) { all.push_front(1); }), 1);
}
#endif

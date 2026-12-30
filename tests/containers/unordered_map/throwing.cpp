// What is left when an element can't be copied, when a hash or a comparison
// fails, or when there is no memory.
#include "../tables.hpp"

namespace hs = headstart;

#if HEADSTART_EXCEPTIONS
namespace {
struct hash_of_fragile {
  hs::size_t operator()(const fragile &one) const {
    fragile::use_up(fragile::compares_left);
    return static_cast<hs::size_t>(one.value) % 4;
  }
};
/// Its hash isn't kept in the nodes, so that it is needed again and again.
struct hash_that_fails {
  hs::size_t operator()(int key) const {
    fragile::use_up(fragile::compares_left);
    return static_cast<hs::size_t>(key);
  }
};
struct comparison_that_fails {
  bool operator()(int a, int b) const {
    fragile::use_up(fragile::compares_left);
    return a == b;
  }
};
/// An allocator that has memory for `copies_left` more blocks.
template <class T> struct poor_allocator {
  using value_type = T;
  poor_allocator() = default;
  template <class U> poor_allocator(const poor_allocator<U> & /*other*/) {}
  T *allocate(hs::size_t count) {
    fragile::use_up(fragile::copies_left);
    return hs::allocator<T>().allocate(count);
  }
  void deallocate(T *place, hs::size_t count) {
    hs::allocator<T>().deallocate(place, count);
  }
  friend bool operator==(const poor_allocator &, const poor_allocator &) {
    return true;
  }
  friend bool operator!=(const poor_allocator &, const poor_allocator &) {
    return false;
  }
};

using set = hs::unordered_set<fragile, hash_of_fragile>;
using multiset = hs::unordered_multiset<fragile, hash_of_fragile>;

template <class C> C make_seven() {
  C all;
  for (int i = 1; i < 8; ++i) {
    all.insert(i);
  }
  return all;
}
/// Lets a table without room for one more fail in each way.
template <class C, class Action> int leaves_seven(Action action) {
  return fails_well(make_seven<C>, action, [](const C &all, int /*living*/) {
    CHECK_EQ(digits(all), 1234567);
  });
}
template <class C> void grows_or_stays() {
  CHECK(leaves_seven<C>([](C &all) { all.insert(8); }) > 0);
  CHECK(leaves_seven<C>([](C &all) { all.rehash(1000); }) > 0);
  CHECK(leaves_seven<C>([](C &all) { all.reserve(1000); }) > 0);
  CHECK(leaves_seven<C>([](C &all) { all.erase(4); }) >= 0);
  CHECK(leaves_seven<C>([](C &all) { all.erase(all.begin()); }) >= 0);
  CHECK(leaves_seven<C>([](C &all) { const C copy(all); }) > 0);
  CHECK(leaves_seven<C>([](C &all) {
          C other;
          other.insert(9);
          all.merge(other);
        }) > 0);
}
} // namespace

// They only run, because an exception in a constant is an error.
TEST(unordered_map, is_as_before_when_something_fails) {
  is_as_before_when_something_fails<set>();
  is_as_before_when_something_fails<multiset>();
}
TEST(unordered_map, stays_usable_when_something_fails) {
  stays_usable_when_something_fails<multiset>();
}
TEST(unordered_map, merges_without_a_loss) { merges_without_a_loss<set>(); }
TEST(unordered_map, keeps_a_node_when_a_comparison_fails) {
  keeps_a_node_when_a_comparison_fails<set>();
}
TEST(unordered_map, that_cant_be_made_leaves_nothing) {
  that_cant_be_made_leaves_nothing<set>();
}
TEST(unordered_map, is_as_before_when_it_cannot_grow) {
  grows_or_stays<hs::unordered_set<int, hs::hash<int>, hs::equal_to<int>,
                                   poor_allocator<int>>>();
  grows_or_stays<hs::unordered_multiset<
      int, hash_that_fails, comparison_that_fails, poor_allocator<int>>>();
}
#endif

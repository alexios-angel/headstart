#include "../nodes.hpp"
#include "check.hpp"

#include <headstart/list.hpp>

namespace hs = headstart;

template <int Follows>
using booked = hs::list<int, booking_allocator<int, Follows>>;

template <int Follows> HEADSTART_CONSTEXPR20 void assigns() {
  using alloc = booking_allocator<int, Follows>;
  book all;
  {
    const booked<Follows> from({1, 2, 3}, alloc(all, 1));
    booked<Follows> to({4}, alloc(all, 2));
    to = from;
    CHECK(to == from);
    CHECK_EQ(to.get_allocator().number, (Follows & copies) != 0 ? 1 : 2);

    booked<Follows> source({1, 2, 3}, alloc(all, 3));
    const int *const place = &source.front();
    to = static_cast<booked<Follows> &&>(source);
    CHECK(to == from);
    CHECK_EQ(&to.front() == place, (Follows & moves) != 0);
    CHECK_EQ(to.get_allocator().number, (Follows & moves) != 0    ? 3
                                        : (Follows & copies) != 0 ? 1
                                                                  : 2);
    // With the same number, nodes can go from one to the other in any case.
    booked<Follows> other({5}, to.get_allocator());
    const int *const other_place = &other.front();
    to = static_cast<booked<Follows> &&>(other);
    CHECK(&to.front() == other_place);
    CHECK_EQ(all.all_living(), all.all_blocks());
  }
  for (int i = 0; i < 8; ++i) {
    CHECK_EQ(all.blocks[i], 0);
    CHECK_EQ(all.living[i], 0);
  }
}
CONSTEXPR_20_TEST(list, assigns_with_its_allocator) {
  assigns<never>();
  assigns<copies>();
  assigns<moves>();
  assigns<copies | moves>();
}

CONSTEXPR_20_TEST(list, exchanges_its_allocator) {
  using alloc = booking_allocator<int, swaps>;
  book all;
  booked<swaps> a({1, 2}, alloc(all, 1));
  booked<swaps> b({3}, alloc(all, 2));
  swap(a, b);
  CHECK_EQ(a.get_allocator().number, 2);
  CHECK_EQ(b.get_allocator().number, 1);
  CHECK_EQ(b.size(), 2U);
}

CONSTEXPR_20_TEST(list, is_made_with_an_allocator) {
  using alloc = booking_allocator<int>;
  book all;
  booked<never> first({1, 2}, alloc(all, 1));
  const booked<never> copy(first);
  CHECK_EQ(copy.get_allocator().number, 1);
  const booked<never> other(first, alloc(all, 2));
  CHECK_EQ(other.get_allocator().number, 2);
  CHECK(other == first);
  const int *const place = &first.front();
  booked<never> moved(static_cast<booked<never> &&>(first), alloc(all, 1));
  CHECK(&moved.front() == place);
  const booked<never> away(static_cast<booked<never> &&>(moved), alloc(all, 3));
  CHECK(&away.front() != place);
  CHECK(away == copy);
  const booked<never> none(alloc(all, 4));
  CHECK_EQ(none.get_allocator().number, 4);
  const booked<never> three(3, 7, alloc(all, 5));
  CHECK_EQ(three.back(), 7);
}

// One block for each element, and what goes comes back at once.
CONSTEXPR_20_TEST(list, asks_its_allocator_for_each_element) {
  book seen;
  using alloc = booking_allocator<int>;
  {
    booked<never> all{alloc(seen, 1)};
    const auto is_right = [&] {
      return seen.living[1] == static_cast<int>(all.size()) &&
             seen.blocks[1] == seen.living[1];
    };
    for (int i = 0; i < 6; ++i) {
      all.push_back(i % 3);
      CHECK(is_right());
    }
    all.insert(all.begin(), 4, 7);
    CHECK(is_right());
    all.erase(all.begin(), ++(++all.begin()));
    CHECK(is_right());
    all.resize(12);
    CHECK(is_right());
    all.sort();
    all.unique();
    CHECK(is_right());
    CHECK_EQ(all.size(), 4U);
    all.remove(2);
    CHECK(is_right());
    all.assign(5, 2);
    CHECK(is_right());
    all.assign({1, 2, 3});
    CHECK(is_right());
    all.clear();
    CHECK(is_right());
    all.emplace(all.end(), 1);
  }
  CHECK_EQ(seen.living[1], 0);
  CHECK_EQ(seen.blocks[1], 0);
}

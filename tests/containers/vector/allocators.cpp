#include "../allocators.hpp"
#include "check.hpp"

#include <headstart/vector.hpp>

namespace hs = headstart;

template <int Follows>
using numbered = hs::vector<int, numbered_allocator<int, Follows>>;

template <int Follows> constexpr void assigns() {
  using alloc = numbered_allocator<int, Follows>;
  const numbered<Follows> from({1, 2, 3}, alloc(1));
  numbered<Follows> to({4}, alloc(2));
  to = from;
  CHECK(to == from);
  CHECK_EQ(to.get_allocator().number, (Follows & copies) != 0 ? 1 : 2);

  numbered<Follows> source({1, 2, 3}, alloc(3));
  const int *const place = source.data();
  to = static_cast<numbered<Follows> &&>(source);
  CHECK(to == from);
  CHECK_EQ(to.data() == place, (Follows & moves) != 0);
  CHECK_EQ(to.get_allocator().number, (Follows & moves) != 0    ? 3
                                      : (Follows & copies) != 0 ? 1
                                                                : 2);
  // With the same number, memory can go from one to the other in any case.
  numbered<Follows> other({5}, to.get_allocator());
  const int *const other_place = other.data();
  to = static_cast<numbered<Follows> &&>(other);
  CHECK(to.data() == other_place);
}
CONSTEXPR_20_TEST(vector, assigns_with_its_allocator) {
  assigns<never>();
  assigns<copies>();
  assigns<moves>();
  assigns<copies | moves>();
}

CONSTEXPR_20_TEST(vector, exchanges_its_allocator) {
  using alloc = numbered_allocator<int, swaps>;
  numbered<swaps> a({1, 2}, alloc(1));
  numbered<swaps> b({3}, alloc(2));
  swap(a, b);
  CHECK_EQ(a.get_allocator().number, 2);
  CHECK_EQ(b.get_allocator().number, 1);
  CHECK_EQ(b.size(), 2U);
}

CONSTEXPR_20_TEST(vector, is_made_with_an_allocator) {
  using alloc = numbered_allocator<int>;
  numbered<never> first({1, 2}, alloc(1));
  const numbered<never> copy(first);
  CHECK_EQ(copy.get_allocator().number, 1);
  const numbered<never> other(first, alloc(2));
  CHECK_EQ(other.get_allocator().number, 2);
  CHECK(other == first);
  const int *const place = first.data();
  numbered<never> moved(static_cast<numbered<never> &&>(first), alloc(1));
  CHECK(moved.data() == place);
  const numbered<never> away(static_cast<numbered<never> &&>(moved), alloc(3));
  CHECK(away.data() != place);
  CHECK(away == copy);
  const numbered<never> none(alloc(4));
  CHECK_EQ(none.get_allocator().number, 4);
  const numbered<never> three(3, 7, alloc(5));
  CHECK_EQ(three[2], 7);
}

/// An allocator that makes and ends elements itself, and counts them.
struct counts {
  int living = 0;
  int made = 0;
};
template <class T> struct counting_allocator {
  using value_type = T;
  counts *seen;

  constexpr explicit counting_allocator(counts &in) : seen(&in) {}
  [[nodiscard]] constexpr T *allocate(hs::size_t count) {
    return hs::allocator<T>().allocate(count);
  }
  constexpr void deallocate(T *place, hs::size_t count) {
    hs::allocator<T>().deallocate(place, count);
  }
  template <class... Args> constexpr void construct(T *place, Args &&...args) {
    hs::construct_at(place, static_cast<Args &&>(args)...);
    ++seen->living;
    ++seen->made;
  }
  constexpr void destroy(T *place) {
    hs::destroy_at(place);
    --seen->living;
  }
  friend constexpr bool operator==(const counting_allocator &a,
                                   const counting_allocator &b) {
    return a.seen == b.seen;
  }
  friend constexpr bool operator!=(const counting_allocator &a,
                                   const counting_allocator &b) {
    return a.seen != b.seen;
  }
};

CONSTEXPR_20_TEST(vector, asks_its_allocator_for_each_element) {
  counts all_counts;
  const int &living = all_counts.living;
  using alloc = counting_allocator<int>;
  using counted = hs::vector<int, alloc>;
  const auto is_right = [&](const counted &all) {
    return living == static_cast<int>(all.size());
  };
  {
    counted all{alloc(all_counts)};
    for (int i = 0; i < 20; ++i) {
      all.push_back(i);
      CHECK(is_right(all));
    }
    all.insert(all.begin() + 3, 4, 7);
    CHECK(is_right(all));
    all.erase(all.begin(), all.begin() + 5);
    CHECK(is_right(all));
    all.resize(30);
    CHECK(is_right(all));
    all.assign(all.capacity() + 1, 2);
    CHECK(is_right(all));
    all.assign({1, 2, 3});
    CHECK(is_right(all));
    const int made = all_counts.made;
    all.shrink_to_fit(); // It makes each of the three in another place.
    CHECK(is_right(all));
    CHECK_EQ(all_counts.made, made + 3);
    all.clear();
    CHECK_EQ(living, 0);
    all.emplace(all.end(), 1);
  }
  CHECK_EQ(living, 0);
}

namespace {
/// Ends each element with a call of its destructor, also a number.
template <class T> struct ending_allocator {
  using value_type = T;
  [[nodiscard]] HEADSTART_CONSTEXPR20 T *allocate(hs::size_t count) {
    return hs::allocator<T>().allocate(count);
  }
  HEADSTART_CONSTEXPR20 void deallocate(T *place, hs::size_t count) {
    hs::allocator<T>().deallocate(place, count);
  }
  template <class U> constexpr void destroy(U *place) { place->~U(); }
};
} // namespace
CONSTEXPR_20_TEST(vector, of_numbers_that_its_allocator_ends) {
  hs::vector<int, ending_allocator<int>> all{1, 2, 3};
  all.pop_back();
  all.push_back(4);
  all.erase(all.begin());
  all.resize(9, 5);
  CHECK_EQ(all.front() * 10 + all.back(), 25);
  all.clear();
  all.shrink_to_fit();
  all.push_back(6);
  CHECK_EQ(all.back(), 6);
}

// Where the elements are, and what memory they need.
#include "../nodes.hpp"
#include "../pages.hpp"

namespace hs = headstart;

namespace {
/// Counts how often somebody asks for memory.
template <class T> struct counting_allocator {
  using value_type = T;
  int *calls;

  constexpr explicit counting_allocator(int &count) : calls(&count) {}
  template <class U>
  constexpr counting_allocator(const counting_allocator<U> &other)
      : calls(other.calls) {}
  [[nodiscard]] constexpr T *allocate(hs::size_t count) {
    ++*calls;
    return hs::allocator<T>().allocate(count);
  }
  constexpr void deallocate(T *place, hs::size_t count) {
    hs::allocator<T>().deallocate(place, count);
  }
  friend constexpr bool operator==(const counting_allocator &a,
                                   const counting_allocator &b) {
    return a.calls == b.calls;
  }
  friend constexpr bool operator!=(const counting_allocator &a,
                                   const counting_allocator &b) {
    return a.calls != b.calls;
  }
};
} // namespace

CONSTEXPR_20_TEST(deque, leaves_its_elements_where_they_are) {
  hs::deque<large> all{5};
  const large *const place = &all.front();
  for (int i = 0; i < 100; ++i) {
    all.push_back(i);
    all.push_front(i);
  }
  CHECK(&all[100] == place);
  for (int i = 0; i < 100; ++i) {
    all.pop_back();
    all.pop_front();
  }
  CHECK_EQ(all.size(), 1U);
  CHECK(&all.front() == place);
}

// A page that is empty at one end is the next one at the other end.
CONSTEXPR_20_TEST(deque, needs_no_new_memory_for_a_queue) {
  int calls = 0;
  using alloc = counting_allocator<large>;
  hs::deque<large, alloc> all(20, 0, alloc(calls));
  const auto goes_round = [&] {
    for (int i = 0; i < 100; ++i) {
      all.push_back(i);
      all.pop_front();
    }
    for (int i = 0; i < 100; ++i) {
      all.push_front(i);
      all.pop_back();
    }
  };
  goes_round();
  const int before = calls;
  goes_round();
  CHECK_EQ(calls, before);
  CHECK_EQ(all.back().value, 80);
}

// Those on the longer side stay where they are.
CONSTEXPR_20_TEST(deque, moves_only_the_shorter_side) {
  hs::deque<large> all = numbers(0, 40);
  const large *const last = &all.back();
  all.insert(all.begin() + 5, 3, 7);
  CHECK(&all.back() == last);
  all.emplace(all.begin() + 5, 7);
  CHECK(&all.back() == last);
  all.erase(all.begin() + 5, all.begin() + 9);
  CHECK(&all.back() == last);
  const large *const first = &all.front();
  all.insert(all.end() - 5, 3, 7);
  CHECK(&all.front() == first);
  all.erase(all.end() - 8, all.end() - 5);
  CHECK(&all.front() == first);
  CHECK(all == numbers(0, 40));
}

namespace {
using booking_deque = hs::deque<large, booking_allocator<large>>;

/// Fills 13 pages, takes 90 of the 100 elements away again, and looks how many
/// pieces of memory are left: the array of pages, at most three pages with
/// elements, and one more at each end.
template <class Action> HEADSTART_CONSTEXPR20 void shrinks(Action take_away) {
  book seen;
  booking_deque all(100, 1, booking_allocator<large>(seen, 1));
  CHECK(seen.blocks[1] >= 14);
  take_away(all);
  CHECK_EQ(all.size(), 10U);
  CHECK(seen.blocks[1] <= 6);
}
} // namespace

CONSTEXPR_20_TEST(deque, gives_pages_back) {
  shrinks([](booking_deque &all) { all.erase(all.begin(), all.end() - 10); });
  shrinks([](booking_deque &all) { all.erase(all.begin() + 10, all.end()); });
  shrinks([](booking_deque &all) { all.resize(10); });
  shrinks([](booking_deque &all) {
    for (int i = 0; i < 90; ++i) {
      all.pop_front();
    }
  });
  shrinks([](booking_deque &all) {
    for (int i = 0; i < 90; ++i) {
      all.pop_back();
    }
  });
}

CONSTEXPR_20_TEST(deque, needs_no_memory_without_elements) {
  book seen;
  booking_deque all(20, 1, booking_allocator<large>(seen, 1));
  all.resize(1);
  all.shrink_to_fit();
  CHECK_EQ(seen.blocks[1], 2);
  CHECK_EQ(all.back().value, 1);
  all.clear();
  all.shrink_to_fit();
  CHECK_EQ(seen.blocks[1], 0);
  all.shrink_to_fit();
  all.push_front(2);
  CHECK_EQ(all.size(), 1U);
}

CONSTEXPR_20_TEST(deque, knows_its_limits) {
  CHECK_EQ(hs::deque<char>().max_size(), static_cast<hs::size_t>(-1) / 2);
  CHECK_EQ(hs::deque<int>().max_size(), static_cast<hs::size_t>(-1) / 4);
}

#if HEADSTART_EXCEPTIONS
// They only run, because an exception in a constant is an error.
template <class Action>
static void is_too_long(hs::deque<int> all, Action action) {
  const hs::deque<int> before = all;
  bool thrown = false;
  try {
    action(all);
  } catch (const hs::length_error &) {
    thrown = true;
  }
  CHECK(thrown);
  CHECK(all == before);
}
TEST(deque, refuses_what_no_memory_can_hold) {
  using ints = hs::deque<int>;
  const hs::size_t most = ints().max_size();
  is_too_long({1, 2}, [=](ints &all) { all.resize(most + 1); });
  is_too_long({1, 2}, [=](ints &all) { all.resize(most + 1, 3); });
  is_too_long({1, 2}, [=](ints &all) { all.insert(all.begin(), most, 3); });
  is_too_long({1, 2}, [=](ints &all) { all.insert(all.end(), most, 3); });
  is_too_long({}, [=](ints &) { ints(most + 1, 3); });
  // More than any number, together with those that are there.
  const auto all_bits = static_cast<hs::size_t>(-1);
  is_too_long({1, 2}, [=](ints &all) { all.insert(all.end(), all_bits, 3); });
  is_too_long({1, 2}, [=](ints &all) { all.insert(all.begin(), all_bits, 3); });
  is_too_long({1, 2, 3},
              [=](ints &all) { all.insert(all.begin() + 1, all_bits, 3); });
}

TEST(deque, at_looks_at_the_number) {
  hs::deque<int> all{1, 2};
  const hs::deque<int> &same = all;
  CHECK_EQ(all.at(1), 2);
  CHECK_EQ(same.at(0), 1);
  int thrown = 0;
  for (const hs::size_t i : {hs::size_t{2}, static_cast<hs::size_t>(-1)}) {
    try {
      static_cast<void>(all.at(i));
    } catch (const hs::out_of_range &) {
      ++thrown;
    }
    try {
      static_cast<void>(same.at(i));
    } catch (const hs::out_of_range &) {
      ++thrown;
    }
  }
  CHECK_EQ(thrown, 4);
}
#endif

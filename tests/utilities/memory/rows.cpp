// Rows of objects in memory that has none yet, and memory for them.
#include "check.hpp"

#include <headstart/iterator.hpp>
#include <headstart/list.hpp>
#include <headstart/memory.hpp>
#include <memory> // clang 14 can't make an owner of nothing in a constant

namespace hs = headstart;

namespace {
/// Counts how many of it are alive.
struct counted {
  int *alive = nullptr;
  int value = 0;
  counted() = default;
  HEADSTART_CONSTEXPR20 counted(int *a, int v) : alive(a), value(v) {
    ++*alive;
  }
  HEADSTART_CONSTEXPR20 counted(const counted &other)
      : alive(other.alive), value(other.value) {
    ++*alive;
  }
  HEADSTART_CONSTEXPR20 counted(counted &&other) noexcept
      : alive(other.alive), value(other.value) {
    ++*alive;
    other.value = -1;
  }
  counted &operator=(const counted &) = delete;
  HEADSTART_CONSTEXPR20 ~counted() {
    if (alive != nullptr) {
      --*alive;
    }
  }
};
struct never_empty {
  int value;
  constexpr explicit never_empty(int v) : value(v) {}
};
} // namespace

CONSTEXPR_20_TEST(allocator, gives_memory_without_objects) {
  int alive = 0;
  hs::allocator<counted> memory;
  counted *place = memory.allocate(3);
  CHECK_EQ(alive, 0);
  hs::construct_at(place, &alive, 1);
  hs::construct_at(place + 1, &alive, 2);
  CHECK_EQ(alive, 2);
  hs::destroy(place, place + 2);
  CHECK_EQ(alive, 0);
  memory.deallocate(place, 3);
}

namespace {
/// Owns memory from its first moment on.
struct owner {
  int *number = new int(1);
  owner() = default;
  owner(const owner &) = delete;
  owner &operator=(const owner &) = delete;
  HEADSTART_CONSTEXPR20 ~owner() { delete number; }
};
} // namespace
CONSTEXPR_20_TEST(allocator, leaves_no_object_behind) {
  hs::allocator<owner> memory;
  owner *place = memory.allocate(2);
  CHECK_EQ(*hs::construct_at(place)->number, 1);
  hs::destroy_at(place);
  memory.deallocate(place, 2);
}
CONSTEXPR_20_TEST(allocator, gives_memory_for_arrays) {
  int alive = 0;
  hs::allocator<counted[2]> memory;
  counted(*place)[2] = memory.allocate(3);
  hs::construct_at(&place[2][1], &alive, 5);
  CHECK_EQ(alive * 10 + place[2][1].value, 15);
  hs::destroy_at(&place[2][1]);
  CHECK_EQ(alive, 0);
  memory.deallocate(place, 3);
}
// The nodes of a list are compared with its end, which is somewhere else.
CONSTEXPR_20_TEST(allocator, gives_addresses_that_can_be_compared) {
  hs::allocator<owner> memory;
  owner *place = memory.allocate(1);
  const owner other;
  CHECK(place != &other);
  memory.deallocate(place, 1);
}

CONSTEXPR_20_TEST(rows, are_copied_and_moved) {
  int alive = 0;
  {
    const counted from[2] = {{&alive, 1}, {&alive, 2}};
    hs::allocator<counted> memory;
    counted *copies = memory.allocate(2);
    counted *moved = memory.allocate(2);
    CHECK_EQ(hs::uninitialized_copy(from, from + 2, copies), copies + 2);
    CHECK_EQ(alive, 4);
    CHECK_EQ(copies[1].value, 2);
    CHECK_EQ(hs::uninitialized_move(copies, copies + 2, moved), moved + 2);
    CHECK_EQ(moved[1].value, 2);
    CHECK_EQ(copies[1].value, -1);
    CHECK_EQ(hs::destroy_n(copies, 2), copies + 2);
    hs::destroy(moved, moved + 2);
    CHECK_EQ(alive, 2);
    CHECK_EQ(hs::uninitialized_copy_n(from, 2, moved), moved + 2);
    CHECK_EQ(moved[0].value, 1);
    hs::destroy_at(moved);
    hs::destroy_at(moved + 1);
    memory.deallocate(copies, 2);
    memory.deallocate(moved, 2);
  }
  CHECK_EQ(alive, 0);
}

CONSTEXPR_20_TEST(rows, are_moved_by_their_number) {
  int from[3] = {1, 2, 3};
  hs::list<int> one_by_one{4, 5};
  hs::allocator<int> memory;
  int *place = memory.allocate(4);
  const auto both = hs::uninitialized_move_n(from, 3, place);
  CHECK_EQ(both.first, from + 3);
  CHECK_EQ(both.second, place + 3);
  CHECK_EQ(hs::uninitialized_move_n(from, 0, place).second, place);
  const auto behind =
      hs::uninitialized_move_n(one_by_one.begin(), 1, place + 3);
  CHECK_EQ(*behind.first, 5);
  CHECK_EQ(behind.second, place + 4);
  CHECK_EQ(place[0] * 100 + place[2] * 10 + place[3], 134);
  memory.deallocate(place, 4);
}

CONSTEXPR_20_TEST(rows, are_made_of_one_value_or_none) {
  hs::allocator<int> memory;
  int *place = memory.allocate(4);
  hs::uninitialized_fill(place, place + 2, 7);
  CHECK_EQ(hs::uninitialized_fill_n(place + 2, 2, 8), place + 4);
  CHECK_EQ(place[1], 7);
  CHECK_EQ(place[3], 8);
  hs::uninitialized_value_construct(place, place + 2);
  CHECK_EQ(hs::uninitialized_value_construct_n(place + 2, 1), place + 3);
  CHECK_EQ(place[1] + place[2], 0);
  CHECK_EQ(place[3], 8);
  hs::uninitialized_default_construct(place, place + 1);
  CHECK_EQ(hs::uninitialized_default_construct_n(place, 2), place + 2);
  memory.deallocate(place, 4);
}

CONSTEXPR_20_TEST(rows, of_plain_numbers_are_copied_too) {
  const int from[3] = {1, 2, 3};
  hs::allocator<int> memory;
  int *place = memory.allocate(6);
  CHECK_EQ(hs::uninitialized_copy(from, from + 3, place), place + 3);
  CHECK_EQ(hs::uninitialized_copy(from, from, place + 3), place + 3);
  CHECK_EQ(hs::uninitialized_copy_n(hs::make_reverse_iterator(from + 3), 3,
                                    place + 3),
           place + 6);
  CHECK_EQ(place[2], 3);
  CHECK_EQ(place[3], 3);
  CHECK_EQ(place[5], 1);
  memory.deallocate(place, 6);
}

// A constant of C++17 has no memory without objects, so the new ones take the
// place of old ones. That works for all that end without doing anything.
CONSTEXPR_TEST(rows, of_plain_numbers_work_in_an_array) {
  const int from[3] = {1, 2, 3};
  int to[4] = {9, 9, 9, 9};
  CHECK_EQ(hs::uninitialized_copy(from, from + 3, to), to + 3);
  CHECK_EQ(to[2] * 10 + to[3], 39);
  CHECK_EQ(hs::uninitialized_copy_n(from + 1, 2, to), to + 2);
  CHECK_EQ(hs::uninitialized_move(from, from + 1, to + 3), to + 4);
  CHECK_EQ(to[0] * 10 + to[3], 21);
  CHECK_EQ(hs::uninitialized_move_n(from, 2, to).second, to + 2);
  CHECK_EQ(to[0] * 10 + to[1], 12);
  hs::uninitialized_fill(to, to + 2, 7);
  CHECK_EQ(hs::uninitialized_fill_n(to + 2, 2, 8), to + 4);
  CHECK_EQ(to[1] * 10 + to[3], 78);
  hs::uninitialized_value_construct(to, to + 1);
  CHECK_EQ(hs::uninitialized_value_construct_n(to + 1, 1), to + 2);
  CHECK_EQ(to[0] + to[1], 0);
  hs::uninitialized_default_construct(to, to + 1);
  CHECK_EQ(hs::uninitialized_default_construct_n(to + 1, 1), to + 2);
  CHECK_EQ(to[2], 8);
  CHECK_EQ(*hs::construct_at(to, 5), 5);
  hs::destroy_at(to);
  hs::destroy(to, to + 2);
  CHECK_EQ(hs::destroy_n(to, 4), to + 4);

  never_empty one(1);
  CHECK_EQ(hs::construct_at(&one, 2)->value, 2);
}

CONSTEXPR_TEST(memory, addresses_of_pointers) {
  int object = 1;
  int *pointer = &object;
  CHECK_EQ(hs::to_address(pointer), &object);
  CHECK_EQ(hs::to_address(hs::make_reverse_iterator(&object + 1)), &object);
  CHECK_EQ(hs::pointer_traits<int *>::pointer_to(object), &object);
  CHECK_EQ(hs::assume_aligned<alignof(int)>(pointer), &object);
}

// Addresses are numbers only at run time.
TEST(memory, align_finds_the_next_place) {
  alignas(16) unsigned char bytes[64];
  void *place = bytes + 1;
  hs::size_t room = 63;
  CHECK_EQ(hs::align(16, 20, place, room), bytes + 16);
  CHECK_EQ(place, bytes + 16);
  CHECK_EQ(room, 48U);
  CHECK_EQ(hs::align(16, 49, place, room), nullptr);
  CHECK_EQ(room, 48U);
  // There are 48 bytes, but only 32 behind the next multiple of 32.
  alignas(32) unsigned char wide[64];
  void *middle = wide + 16;
  CHECK_EQ(hs::align(32, 33, middle, room), nullptr);
  CHECK_EQ(hs::align(32, 32, middle, room), wide + 32);
  CHECK(hs::is_sufficiently_aligned<16>(bytes));
  CHECK(!hs::is_sufficiently_aligned<16>(bytes + 8));
}

// Memory with a large alignment comes from another operator new.
TEST(allocator, keeps_a_large_alignment) {
  struct alignas(256) wide {
    int values[64];
  };
  hs::allocator<wide> memory;
  wide *place = memory.allocate(2);
  CHECK(hs::is_sufficiently_aligned<256>(place));
  memory.deallocate(place, 2);
  never_empty *others = hs::allocator<never_empty>().allocate(2);
  CHECK_EQ(hs::construct_at(others + 1, 5)->value, 5);
  hs::allocator<never_empty>().deallocate(others, 2);
}

#if HEADSTART_EXCEPTIONS
namespace {
struct throws_third {
  int *alive;
  throws_third(int *a) : alive(a) {
    if (*alive == 2) {
      throw 3;
    }
    ++*alive;
  }
  throws_third(const throws_third &) = delete;
  throws_third &operator=(const throws_third &) = delete;
  ~throws_third() { --*alive; }
};
} // namespace
// Before C++26 no constant can throw.
TEST(rows, end_what_they_made_when_one_throws) {
  int alive = 0;
  int *from[4] = {&alive, &alive, &alive, &alive};
  hs::allocator<throws_third> memory;
  throws_third *place = memory.allocate(4);
  int caught = 0;
  try {
    static_cast<void>(hs::uninitialized_copy(from, from + 4, place));
  } catch (int thrown) {
    caught = thrown;
  }
  CHECK_EQ(caught, 3);
  CHECK_EQ(alive, 0);
  memory.deallocate(place, 4);
}
#endif

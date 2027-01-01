// allocator_traits and pointer_traits fill in what a class leaves out.
#include "check.hpp"

#include <headstart/memory.hpp>

namespace hs = headstart;

namespace {
/// Has only what an allocator must have, and counts.
template <class T> struct smallest {
  using value_type = T;
  int *given;
  constexpr explicit smallest(int *g) : given(g) {}
  template <class U>
  constexpr smallest(const smallest<U> &other) : given(other.given) {}
  HEADSTART_CONSTEXPR20 T *allocate(hs::size_t count) {
    *given += static_cast<int>(count);
    return hs::allocator<T>().allocate(count);
  }
  HEADSTART_CONSTEXPR20 void deallocate(T *place, hs::size_t count) {
    *given -= static_cast<int>(count);
    hs::allocator<T>().deallocate(place, count);
  }
};
/// Has everything, and all of it is different.
template <class T> struct largest : smallest<T> {
  using smallest<T>::smallest;
  using size_type = unsigned short;
  using difference_type = short;
  using propagate_on_container_copy_assignment = hs::true_type;
  using is_always_equal = hs::true_type;
  template <class U> struct rebind {
    using other = largest<U>;
  };
  template <class U> constexpr void construct(U *place, int value) {
    hs::construct_at(place, value + 1);
  }
  template <class U> constexpr void destroy(U *) { ++*this->given; }
  [[nodiscard]] constexpr size_type max_size() const { return 9; }
  [[nodiscard]] constexpr largest
  select_on_container_copy_construction() const {
    return largest(nullptr);
  }
};
template <class T> struct fancy {
  using element_type = T;
  T *plain;
  constexpr T *operator->() const { return plain; }
  static constexpr fancy pointer_to(T &object) { return {&object}; }
};
template <class T, class U> inline constexpr bool same = hs::is_same_v<T, U>;
} // namespace

using few = hs::allocator_traits<smallest<int>>;
static_assert(same<few::pointer, int *>);
static_assert(same<few::const_pointer, const int *>);
static_assert(same<few::void_pointer, void *>);
static_assert(same<few::size_type, hs::size_t>);
static_assert(same<few::difference_type, hs::ptrdiff_t>);
static_assert(same<few::rebind_alloc<char>, smallest<char>>);
static_assert(!few::is_always_equal::value);
static_assert(!few::propagate_on_container_swap::value);
using many = hs::allocator_traits<largest<int>>;
static_assert(same<many::size_type, unsigned short>);
static_assert(same<many::rebind_alloc<char>, largest<char>>);
static_assert(many::is_always_equal::value);
static_assert(many::propagate_on_container_copy_assignment::value);
static_assert(hs::allocator_traits<hs::allocator<int>>::is_always_equal::value);

static_assert(same<hs::pointer_traits<fancy<int>>::rebind<char>, fancy<char>>);
static_assert(
    same<hs::pointer_traits<fancy<int>>::difference_type, hs::ptrdiff_t>);

CONSTEXPR_20_TEST(allocator_traits, has_defaults_for_a_small_allocator) {
  int given = 0;
  smallest<int> alloc(&given);
  int *place = few::allocate(alloc, 2);
  CHECK_EQ(given, 2);
  few::construct(alloc, place, 5);
  CHECK_EQ(*place, 5);
  few::destroy(alloc, place);
  few::deallocate(alloc, place, 2);
  CHECK_EQ(given, 0);
  const auto more = few::allocate_at_least(alloc, 3);
  CHECK_EQ(more.count, 3U);
  few::deallocate(alloc, more.ptr, 3);
  CHECK_EQ(few::max_size(alloc), static_cast<hs::size_t>(-1) / sizeof(int));
  CHECK_EQ(few::select_on_container_copy_construction(alloc).given, &given);
}

CONSTEXPR_20_TEST(allocator_traits, asks_a_large_allocator) {
  int given = 0;
  largest<int> alloc(&given);
  int *place = many::allocate(alloc, 1);
  many::construct(alloc, place, 5);
  CHECK_EQ(*place, 6);
  many::destroy(alloc, place);
  CHECK_EQ(given, 2);
  many::deallocate(alloc, place, 1);
  CHECK_EQ(many::max_size(alloc), 9);
  CHECK_EQ(many::select_on_container_copy_construction(alloc).given, nullptr);
}

namespace {
/// Its memory is a part of it, so that also a constant of C++17 can use it.
struct pool {
  using value_type = int;
  int room[8] = {};
  hs::size_t used = 0;
  constexpr int *allocate(hs::size_t count) {
    used += count;
    return room + (used - count);
  }
  constexpr void deallocate(int *, hs::size_t count) { used -= count; }
};
} // namespace
CONSTEXPR_TEST(allocator_traits, work_with_an_allocator_of_a_constant) {
  using traits = hs::allocator_traits<pool>;
  pool alloc;
  int *place = traits::allocate(alloc, 2);
  traits::construct(alloc, place, 5);
  traits::construct(alloc, place + 1, 6);
  CHECK_EQ(alloc.room[0] * 10 + alloc.room[1], 56);
  const auto more = traits::allocate_at_least(alloc, 3);
  CHECK(more.ptr == place + 2 && more.count == 3);
  CHECK(traits::allocate(alloc, 1, place) == place + 5);
  traits::destroy(alloc, place);
  traits::deallocate(alloc, place, 6);
  CHECK_EQ(alloc.used, 0U);
}

namespace {
/// Ends each object with a call of its destructor, also a number.
template <class T> struct ending : smallest<T> {
  using smallest<T>::smallest;
  template <class U> constexpr void destroy(U *place) { place->~U(); }
};
} // namespace
CONSTEXPR_20_TEST(allocator_traits, gives_back_what_an_allocator_ended) {
  int given = 0;
  ending<int> alloc(&given);
  using traits = hs::allocator_traits<ending<int>>;
  int *const row = traits::allocate(alloc, 3);
  traits::construct(alloc, row + 1, 5);
  traits::destroy(alloc, row + 1);
  traits::construct(alloc, row + 1, 6);
  CHECK_EQ(row[1], 6);
  traits::destroy(alloc, row + 1);
  traits::deallocate(alloc, row, 3);
  CHECK_EQ(given, 0);
}

CONSTEXPR_TEST(pointer_traits, work_with_a_class) {
  int object = 4;
  const auto pointer = hs::pointer_traits<fancy<int>>::pointer_to(object);
  CHECK_EQ(hs::to_address(pointer), &object);
}

namespace {
/// An allocator with pointers that say nothing about themselves.
template <class T> struct silent {
  using value_type = T;
  struct pointer {};
  struct const_pointer {};
  struct void_pointer {};
  struct const_void_pointer {};
  using difference_type = short;
};
template <class T, class = void> inline constexpr bool has_address = false;
template <class T>
inline constexpr bool has_address<
    T, hs::void_t<decltype(hs::to_address(hs::declval<const T &>()))>> = true;
/// With this a comma behind a call can mean anything.
struct comma {
  using value_type = int;
  struct nothing {
    template <class T> friend void operator,(nothing, T) {
      static_assert(sizeof(T) == 0, "nobody may use this comma");
    }
  };
  static nothing max_size() { return {}; }
};
} // namespace
static_assert(
    same<hs::allocator_traits<silent<int>>::size_type, unsigned short>);
static_assert(has_address<fancy<int>> && has_address<int *>);
static_assert(!has_address<int>);
static_assert(decltype(hs::detail::has_max_size<comma>(0))::value);

CONSTEXPR_TEST(memory, all_plain_allocators_are_one) {
  const hs::allocator<long> a = hs::allocator<int>();
  CHECK(a == hs::allocator<int>());
}

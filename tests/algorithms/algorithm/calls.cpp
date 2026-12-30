// What the functions of a user get. C++17 doesn't say that they have to take
// const elements, and many programs have some that don't. A function may also
// change what it remembers.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>

namespace hs = headstart;
using kinds::careful;

namespace {
/// So small that a copy may be quicker than a jump. Nobody may ask for its
/// address with &, as with some smart pointers.
struct item {
  int value = 0;
  constexpr item() = default;
  constexpr item(int number) : value(number) {}
  void operator&() const = delete;
};
/// Somebody forgot to say that its comparison changes nothing.
struct hasty {
  int value = 0;
  constexpr hasty() = default;
  constexpr hasty(int number) : value(number) {}
  // NOLINTNEXTLINE(readability-make-member-function-const): it is for this.
  constexpr bool operator<(const hasty &other) { return value < other.value; }
};
constexpr int value_of(int &x) { return x; }
template <class T> constexpr int value_of(T &x) { return x.value; }

template <class T> struct is_less {
  int calls = 0;
  constexpr bool operator()(T &a, T &b) {
    ++calls;
    return value_of(a) < value_of(b);
  }
};
template <class T> struct is_even {
  int calls = 0;
  constexpr bool operator()(T &x) {
    ++calls;
    return value_of(x) % 2 == 0;
  }
};

constexpr int size = 24;
/// Writes the numbers from 0 to 23 in an order that nobody can see.
template <class T> constexpr void mix(T (&a)[size]) {
  for (int i = 0; i < size; ++i) {
    a[i] = static_cast<T>((i * 7) % size);
  }
}
template <class T> constexpr bool counts_up(T (&a)[size]) {
  for (int i = 0; i < size; ++i) {
    if (value_of(a[i]) != i) {
      return false;
    }
  }
  return true;
}

template <class T> constexpr void check_orders() {
  constexpr is_less<T> less{};
  T a[size] = {};
  T *const end = a + size;
  T *const middle = a + (size / 2);
  mix(a);
  hs::sort(a, end, less);
  CHECK(counts_up(a));
  mix(a);
  hs::stable_sort(a, end, less);
  CHECK(counts_up(a));
  mix(a);
  hs::partial_sort(a, middle, end, less);
  hs::partial_sort(middle, end, end, less);
  CHECK(counts_up(a));
  mix(a);
  hs::sort(a, middle, less);
  hs::sort(middle, end, less);
  hs::inplace_merge(a, middle, end, less);
  CHECK(counts_up(a));
  mix(a);
  T few[3] = {};
  hs::partial_sort_copy(a, end, few, few + 3, less);
  CHECK(value_of(few[0]) == 0 && value_of(few[2]) == 2);
  hs::nth_element(a, middle, end, less);
  CHECK(value_of(*middle) == size / 2);
  hs::make_heap(a, end, less);
  hs::pop_heap(a, end, less);
  hs::push_heap(a, end, less);
  CHECK(hs::is_heap(a, end, less));
  hs::sort_heap(a, end, less);
  CHECK(counts_up(a));
}
template <class T> constexpr void check_neighbors() {
  constexpr is_less<T> less{};
  T a[size] = {};
  T *const end = a + size;
  mix(a);
  CHECK(!hs::is_sorted(a, end, less));
  CHECK(value_of(*hs::min_element(a, end, less)) == 0);
  CHECK(value_of(*hs::max_element(a, end, less)) == size - 1);
  CHECK(value_of(*hs::minmax_element(a, end, less).second) == size - 1);
  // The first one is less than all others, and for this test that is the same.
  CHECK(hs::adjacent_find(a, end, less) == a);
  T b[size] = {};
  CHECK(hs::unique_copy(a, end, b, less) == b + 1);
  CHECK(hs::unique(a, end, less) == a + 1);
}
template <class T> constexpr void check_tests() {
  constexpr is_even<T> even{};
  T a[size] = {};
  T *const end = a + size;
  T *const middle = a + (size / 2);
  mix(a);
  CHECK(hs::partition(a, end, even) == middle);
  CHECK(hs::is_partitioned(a, end, even));
  CHECK(hs::partition_point(a, end, even) == middle);
  mix(a);
  CHECK(hs::stable_partition(a, end, even) == middle);
  CHECK(hs::all_of(a, middle, even) && hs::none_of(middle, end, even));
  CHECK(hs::count_if(a, end, even) == size / 2);
  CHECK(hs::find_if(middle, end, even) == end);
  T b[size] = {};
  CHECK(hs::copy_if(a, end, b, even) == b + (size / 2));
  CHECK(hs::remove_copy_if(a, end, b, even) == b + (size / 2));
  mix(a);
  CHECK(hs::remove_if(a, end, even) == middle);
}
template <class T> constexpr void check_all() {
  check_orders<T>();
  check_neighbors<T>();
  check_tests<T>();
}
} // namespace

CONSTEXPR_TEST(algorithm, hands_over_numbers_as_they_are) { check_all<int>(); }
CONSTEXPR_TEST(algorithm, hands_over_small_objects_as_they_are) {
  check_all<item>();
}
CONSTEXPR_TEST(algorithm, hands_over_other_objects_as_they_are) {
  check_all<careful>();
}
CONSTEXPR_TEST(algorithm, compares_with_an_operator_that_is_not_const) {
  hasty a[size] = {};
  hasty *const end = a + size;
  hasty *const middle = a + (size / 2);
  mix(a);
  hs::sort(a, end);
  CHECK(counts_up(a));
  mix(a);
  hs::stable_sort(a, end);
  CHECK(counts_up(a) && hs::is_sorted(a, end));
  mix(a);
  hs::nth_element(a, middle, end);
  CHECK(middle->value == size / 2);
  hs::sort(a, middle);
  hs::partial_sort(middle, end, end);
  hs::inplace_merge(a, middle, end);
  CHECK(counts_up(a) && hs::max_element(a, end) == end - 1);
}

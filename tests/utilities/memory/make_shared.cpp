// make_shared and its relatives: one piece of memory, and arrays.
#include "check.hpp"

#include <headstart/cstdint.hpp>
#include <headstart/memory.hpp>

#include <memory> // A constant needs it for counting<count>, see allocator.hpp.

namespace hs = headstart;

namespace {
/// Writes down the order in which objects end.
struct member {
  int number = 0;
  int *log = nullptr;
  HEADSTART_CONSTEXPR20 ~member() {
    if (log != nullptr) {
      *log = (*log * 10) + number;
    }
  }
};
struct alignas(64) wide {
  char bytes[64];
};
struct pair_of {
  int a;
  long b;
  constexpr pair_of(int x, long y) : a(x), b(y) {}
};

/// Counts the pieces of memory that it has given.
template <class T> struct counting {
  using value_type = T;
  int *pieces;
  int *made;
  constexpr counting(int *p, int *m) : pieces(p), made(m) {}
  template <class U>
  constexpr counting(const counting<U> &other)
      : pieces(other.pieces), made(other.made) {}
  HEADSTART_CONSTEXPR20 T *allocate(hs::size_t count) {
    ++*pieces;
    return hs::allocator<T>().allocate(count);
  }
  HEADSTART_CONSTEXPR20 void deallocate(T *place, hs::size_t count) {
    --*pieces;
    hs::allocator<T>().deallocate(place, count);
  }
  template <class U, class... Args>
  HEADSTART_CONSTEXPR20 void construct(U *place, Args &&...args) {
    ++*made;
    hs::construct_at(place, static_cast<Args &&>(args)...);
  }
  template <class U> HEADSTART_CONSTEXPR20 void destroy(U *place) {
    --*made;
    hs::destroy_at(place);
  }
  friend constexpr bool operator==(const counting &a, const counting &b) {
    return a.pieces == b.pieces;
  }
  friend constexpr bool operator!=(const counting &a, const counting &b) {
    return !(a == b);
  }
};

// A count has a pointer to its functions and two numbers. Its allocators are
// empty and take no room.
template <class T, template <class, class, class> class Count>
inline constexpr hs::size_t size_of_count =
    sizeof(Count<T, hs::allocator<T>, hs::allocator<T>>);
static_assert(size_of_count<int *, hs::detail::count_around> ==
              (2 * sizeof(int *)) + 8);
static_assert(size_of_count<int, hs::detail::count_of_row> ==
              (3 * sizeof(int *)) + 8);
} // namespace

CONSTEXPR_20_TEST(memory, make_shared_passes_arguments) {
  const auto a = hs::make_shared<const pair_of>(1, 2);
  CHECK_EQ(a->a + a->b, 3);
  CHECK_EQ(a.use_count(), 1);
  CHECK_EQ(*hs::make_shared<int>(), 0);
  *hs::make_shared_for_overwrite<int>() = 4;
}

CONSTEXPR_20_TEST(memory, make_shared_makes_arrays) {
  const hs::shared_ptr<int[]> zeros = hs::make_shared<int[]>(3);
  CHECK_EQ(zeros[0] + zeros[2], 0);
  const hs::shared_ptr<int[3]> sevens = hs::make_shared<int[3]>(7);
  CHECK_EQ(sevens[0] + sevens[2], 14);
  const hs::shared_ptr<int[]> same = sevens;
  CHECK_EQ(same.use_count(), 2);
  const hs::shared_ptr<int[2][3]> table = hs::make_shared<int[2][3]>({1, 2, 3});
  CHECK_EQ(table[1][0] + table[1][2], 4);
  CHECK_EQ(hs::make_shared<int[2]>()[1], 0);
  const auto later = hs::make_shared_for_overwrite<int[]>(2);
  later[1] = 5;
  CHECK_EQ(later[1], 5);
  hs::make_shared_for_overwrite<int[2]>()[0] = 1;
  CHECK(hs::make_shared<int[]>(0) != nullptr);
}
CONSTEXPR_20_TEST(memory, make_shared_makes_rows_of_arrays) {
  const hs::shared_ptr<int[][2]> rows = hs::make_shared<int[][2]>(3, {5, 6});
  CHECK_EQ(rows[2][0] * 10 + rows[2][1], 56);
}

CONSTEXPR_20_TEST(memory, last_element_ends_first) {
  int log = 0;
  {
    const hs::shared_ptr<member[]> row(new member[3]);
    const auto more = hs::make_shared<member[]>(3);
    const auto table = hs::make_shared<member[2][2]>();
    for (int i = 0; i < 3; ++i) {
      more[i].number = i + 1;
      more[i].log = &log;
    }
    for (int i = 0; i < 4; ++i) {
      table[i / 2][i % 2].number = i + 4;
      table[i / 2][i % 2].log = &log;
    }
  }
  CHECK_EQ(log, 7654321);
}

TEST(memory, make_shared_aligns) {
  const auto one = hs::make_shared<wide>();
  const auto row = hs::make_shared<wide[]>(2);
  CHECK_EQ(reinterpret_cast<hs::uintptr_t>(one.get()) % 64, 0U);
  CHECK_EQ(reinterpret_cast<hs::uintptr_t>(row.get()) % 64, 0U);
}

CONSTEXPR_20_TEST(memory, object_and_count_share_a_piece) {
  int pieces = 0;
  int made = 0;
  const counting<int> alloc(&pieces, &made);
  {
    const auto a = hs::allocate_shared<long>(alloc, 5L);
    CHECK_EQ(*a, 5);
    CHECK_EQ(pieces, 1);
    CHECK_EQ(made, 1);
    const auto b = hs::allocate_shared<int[4]>(alloc, 6);
    CHECK_EQ(b[3], 6);
    CHECK_EQ(pieces, 2);
    CHECK_EQ(made, 5);
    CHECK_EQ(hs::allocate_shared<char[]>(alloc, 9, 'x')[8], 'x');
    // What has no value isn't made by the allocator.
    const auto c = hs::allocate_shared_for_overwrite<int>(alloc);
    CHECK_EQ(pieces, 3);
    CHECK_EQ(made, 5);
    int object = 1;
    const hs::shared_ptr<int> d(&object, [](const int *) {}, alloc);
    CHECK_EQ(pieces, 4);
  }
  CHECK_EQ(pieces, 0);
  CHECK_EQ(made, 0);
}

#if HEADSTART_EXCEPTIONS
namespace {
struct breaks {
  int *alive;
  breaks(int *count, int at) : alive(count) {
    if (*count == at) {
      throw at;
    }
    ++*alive;
  }
  breaks(const breaks &other) : breaks(other.alive, 2) {}
  breaks &operator=(const breaks &) = delete;
  ~breaks() { --*alive; }
};
// A variable, because Visual Studio warns of what follows a call that never
// returns.
volatile bool memory_is_gone = true;
template <class T> struct has_none {
  using value_type = T;
  has_none() = default;
  template <class U> explicit has_none(const has_none<U> & /*other*/) {}
  T *allocate(hs::size_t /*count*/) {
    if (memory_is_gone) {
      throw 1;
    }
    return nullptr;
  }
  void deallocate(T * /*place*/, hs::size_t /*count*/) {}
};
template <class F> bool throws(F f) {
  try {
    f();
  } catch (int) {
    return true;
  }
  return false;
}
} // namespace

TEST(memory, failure_leaves_nothing_behind) {
  int pieces = 0;
  int made = 0;
  int alive = 0;
  const counting<int> alloc(&pieces, &made);
  CHECK(throws([&] { return hs::allocate_shared<breaks>(alloc, &alive, 0); }));
  CHECK_EQ(pieces, 0);
  {
    const breaks one(&alive, 9);
    // The second copy is one too many.
    CHECK(throws([&] { return hs::allocate_shared<breaks[]>(alloc, 5, one); }));
    CHECK(throws([&] { return hs::allocate_shared<breaks[5]>(alloc, one); }));
    CHECK_EQ(alive, 1);
  }
  CHECK_EQ(pieces, 0);
  // An object that comes to a shared_ptr ends if there is no count for it.
  int calls = 0;
  int object = 0;
  CHECK(throws([&] {
    return hs::shared_ptr<int>(
        &object, [&](const int *) { ++calls; }, has_none<int>());
  }));
  CHECK_EQ(calls, 1);
}
#endif

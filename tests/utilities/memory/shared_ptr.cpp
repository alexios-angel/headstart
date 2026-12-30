// shared_ptr: who owns an object, and when it ends.
#include "check.hpp"

#include <headstart/memory.hpp>

#include <cstddef>

namespace hs = headstart;

namespace {
struct plain {
  int *ended;
  int legs = 0;
  HEADSTART_CONSTEXPR20 explicit plain(int *e) : ended(e) {}
  plain(const plain &) = delete;
  plain &operator=(const plain &) = delete;
  HEADSTART_CONSTEXPR20 ~plain() { *ended += 1; }
};
/// Its base has no virtual destructor.
struct larger : plain {
  HEADSTART_CONSTEXPR20 explicit larger(int *e) : plain(e) { legs = 4; }
  HEADSTART_CONSTEXPR20 ~larger() { *ended += 10; }
};
struct animal {
  animal() = default;
  animal(const animal &) = delete;
  animal &operator=(const animal &) = delete;
  // GCC before version 13 finds it in a constant only if it has a body.
  // NOLINTNEXTLINE(modernize-use-equals-default)
  HEADSTART_CONSTEXPR20 virtual ~animal() {}
};
struct cat : animal {
  int lives = 9;
};
struct dog : animal {};

/// Counts what it is called for, and with nothing by tens.
struct counter {
  int *calls;
  HEADSTART_CONSTEXPR20 void operator()(const int *object) const {
    *calls += object == nullptr ? 10 : 1;
  }
};
struct cannot_be_deleted {
  int value;

private:
  ~cannot_be_deleted();
};
} // namespace

static_assert(sizeof(hs::shared_ptr<int>) == 2 * sizeof(int *));
static_assert(hs::is_constructible_v<hs::shared_ptr<plain>, larger *>);
static_assert(!hs::is_constructible_v<hs::shared_ptr<larger>, plain *>);
static_assert(!hs::is_convertible_v<int *, hs::shared_ptr<int>>);
static_assert(!hs::is_constructible_v<hs::shared_ptr<int[]>, void *>);
static_assert(hs::is_constructible_v<hs::shared_ptr<const int[]>, int *>);
static_assert(!hs::is_constructible_v<hs::shared_ptr<plain[]>, larger *>);
static_assert(!hs::is_constructible_v<hs::shared_ptr<cannot_be_deleted>,
                                      cannot_be_deleted *>);
static_assert(!hs::is_constructible_v<hs::shared_ptr<int>, int *, int>);
static_assert(
    hs::is_convertible_v<hs::shared_ptr<int[3]>, hs::shared_ptr<int[]>>);
static_assert(
    !hs::is_convertible_v<hs::shared_ptr<int[]>, hs::shared_ptr<int>>);
static_assert(hs::is_nothrow_constructible_v<hs::shared_ptr<int>,
                                             const hs::shared_ptr<int> &>);

CONSTEXPR_20_TEST(memory, last_owner_ends_the_object) {
  int ended = 0;
  {
    hs::shared_ptr<plain> a(new larger(&ended));
    CHECK_EQ(a.use_count(), 1);
    {
      const hs::shared_ptr<plain> b = a;
      CHECK(a == b && a.get() == b.get());
      CHECK_EQ(b.use_count(), 2);
    }
    hs::shared_ptr<const plain> c = static_cast<hs::shared_ptr<plain> &&>(a);
    CHECK(a == nullptr && !a); // NOLINT(bugprone-use-after-move)
    CHECK_EQ(a.use_count(), 0);
    CHECK_EQ(c->legs, 4);
    const auto &same = c;
    c = same;
    CHECK_EQ(c.use_count(), 1);
    CHECK_EQ(ended, 0);
  }
  CHECK_EQ(ended, 11);
}

CONSTEXPR_20_TEST(memory, owner_can_be_replaced) {
  int ended = 0;
  hs::shared_ptr<plain> a(new plain(&ended));
  a.reset(new plain(&ended));
  CHECK_EQ(ended, 1);
  hs::shared_ptr<plain> b(new plain(&ended));
  swap(a, b);
  a = b;
  CHECK_EQ(ended, 2);
  a = nullptr;
  b.reset();
  CHECK_EQ(ended, 3);
}

CONSTEXPR_20_TEST(memory, part_keeps_the_whole) {
  int ended = 0;
  hs::shared_ptr<plain> whole(new plain(&ended));
  hs::shared_ptr<int> part(whole, &whole->legs);
  CHECK_EQ(whole.use_count(), 2);
  CHECK(!part.owner_before(whole) && !whole.owner_before(part));
  whole.reset();
  *part = 3;
  CHECK_EQ(*part, 3);
  const hs::shared_ptr<int> moved(static_cast<hs::shared_ptr<int> &&>(part),
                                  nullptr);
  CHECK(moved.get() == nullptr && moved.use_count() == 1);
  CHECK_EQ(ended, 0);
}

CONSTEXPR_20_TEST(memory, deleter_is_called_once) {
  int calls = 0;
  int object = 1;
  {
    const hs::shared_ptr<int> a(&object, counter{&calls});
    const hs::shared_ptr<const void> b = a;
    CHECK(hs::get_deleter<counter>(b) != nullptr);
    CHECK(hs::get_deleter<counter>(b)->calls == &calls);
  }
  CHECK_EQ(calls, 1);
  {
    const hs::shared_ptr<int> empty(nullptr, counter{&calls});
    CHECK(!empty && empty.use_count() == 1);
  }
  CHECK_EQ(calls, 11);
  hs::shared_ptr<int> c;
  c.reset(&object, counter{&calls});
  c.reset(&object, counter{&calls}, hs::allocator<int>());
  CHECK_EQ(calls, 12);
}
// GCC 11 can't say in a constant that two marks of types aren't the same.
#if HEADSTART_GCC == 11
TEST(memory, deleter_has_to_be_of_the_right_type) {
#else
CONSTEXPR_20_TEST(memory, deleter_has_to_be_of_the_right_type) {
#endif
  int calls = 0;
  int object = 1;
  const hs::shared_ptr<int> a(&object, counter{&calls});
  CHECK(hs::get_deleter<hs::default_delete<int>>(a) == nullptr);
  CHECK(hs::get_deleter<counter>(hs::shared_ptr<int>()) == nullptr);
  const hs::shared_ptr<int> b(new int(2));
  CHECK(hs::get_deleter<hs::default_delete<int>>(b) == nullptr);
}

CONSTEXPR_20_TEST(memory, takes_the_object_of_a_unique_ptr) {
  int ended = 0;
  {
    hs::unique_ptr<larger> sole(new larger(&ended));
    const hs::shared_ptr<plain> a =
        static_cast<hs::unique_ptr<larger> &&>(sole);
    CHECK(sole == nullptr); // NOLINT(bugprone-use-after-move)
    CHECK_EQ(a->legs, 4);
  }
  CHECK_EQ(ended, 11);
  CHECK_EQ(hs::shared_ptr<int>(hs::unique_ptr<int>()).use_count(), 0);
  int calls = 0;
  int object = 1;
  const counter deleter{&calls};
  {
    hs::unique_ptr<int, const counter &> sole(&object, deleter);
    hs::shared_ptr<int> a;
    a = static_cast<hs::unique_ptr<int, const counter &> &&>(sole);
  }
  CHECK_EQ(calls, 1);
}

CONSTEXPR_20_TEST(memory, casts_keep_the_owners) {
  const hs::shared_ptr<animal> a = hs::make_shared<cat>();
  CHECK_EQ(hs::static_pointer_cast<cat>(a)->lives, 9);
  CHECK(hs::const_pointer_cast<animal>(hs::shared_ptr<const animal>(a)) == a);
  hs::shared_ptr<animal> b = a;
  const auto c = hs::static_pointer_cast<const cat>(
      static_cast<hs::shared_ptr<animal> &&>(b));
  CHECK(c != nullptr && c.use_count() == 2);
}
TEST(memory, reinterpret_cast_keeps_the_owners) {
  const hs::shared_ptr<int> a(new int(5));
  const auto bytes = hs::reinterpret_pointer_cast<unsigned char>(a);
  CHECK_EQ(a.use_count(), 2);
  CHECK(static_cast<void *>(bytes.get()) == a.get());
}
#ifdef __cpp_rtti
// GCC's dynamic_cast finds nothing in a constant.
#if HEADSTART_GCC
TEST(memory, dynamic_cast_looks_at_the_type) {
#else
CONSTEXPR_20_TEST(memory, dynamic_cast_looks_at_the_type) {
#endif
  hs::shared_ptr<animal> a = hs::make_shared<cat>();
  CHECK(hs::dynamic_pointer_cast<dog>(a) == nullptr);
  CHECK(hs::dynamic_pointer_cast<dog>(
            static_cast<hs::shared_ptr<animal> &&>(a)) == nullptr);
  CHECK(a != nullptr); // NOLINT(bugprone-use-after-move): it was no dog.
  CHECK_EQ(hs::dynamic_pointer_cast<cat>(a)->lives, 9);
  const auto b =
      hs::dynamic_pointer_cast<cat>(static_cast<hs::shared_ptr<animal> &&>(a));
  CHECK_EQ(b.use_count(), 1);
}
#endif

// Such a deleter takes everything, but not everything can be deleted.
CONSTEXPR_20_TEST(memory, deleter_may_be_a_lambda_for_every_type) {
  int calls = 0;
  const auto deleter = [&](auto *object) {
    ++calls;
    delete object;
  };
  {
    const hs::shared_ptr<int> a(new int(3), deleter);
  }
  CHECK_EQ(calls, 1);
  {
    const hs::shared_ptr<int> a(NULL, [&](auto) { ++calls; });
  }
  CHECK_EQ(calls, 2);
}

namespace {
/// It wants to know how large its objects are.
template <class T> struct needs_size : hs::allocator<T> {
  static constexpr hs::size_t size = sizeof(T);
  needs_size() = default;
  template <class U> constexpr needs_size(const needs_size<U> &) noexcept {}
  template <class U> struct rebind {
    using other = needs_size<U>;
  };
};
} // namespace
TEST(memory, allocator_may_ask_for_the_size_of_a_count) {
  const hs::shared_ptr<int> a(new int(3), hs::default_delete<int>(),
                              needs_size<int>());
  const auto b = hs::allocate_shared<int>(needs_size<int>(), 4);
  CHECK_EQ(*a + *b, 7);
}

static_assert(noexcept(hs::shared_ptr<int>() == hs::shared_ptr<int>()));
static_assert(noexcept(hs::shared_ptr<int>() != nullptr));
CONSTEXPR_20_TEST(memory, shared_ptr_compares) {
  const hs::shared_ptr<int> none;
  const hs::shared_ptr<int> a = hs::make_shared<int>(1);
  CHECK(none == nullptr && nullptr == none && a != nullptr && a != none);
  CHECK(a == hs::shared_ptr<const int>(a));
  CHECK(a <= a && a >= a && !(a < a) && !(a > a));
}
TEST(memory, shared_ptr_sorts_and_hashes) {
  const hs::shared_ptr<int[]> row(new int[2]);
  const hs::shared_ptr<int> first(row, row.get());
  const hs::shared_ptr<int> second(row, row.get() + 1);
  CHECK(first < second && second >= first);
  CHECK_EQ(hs::hash<hs::shared_ptr<int>>()(first),
           hs::hash<int *>()(row.get()));
  // They have the same owners, so they are the same to owner_less.
  const hs::owner_less<> less;
  CHECK(!less(first, second) && !less(second, first));
  CHECK_EQ(hs::owner_hash()(first), hs::owner_hash()(second));
  const hs::shared_ptr<int> other(new int(1));
  CHECK(less(first, other) != less(other, first));
  CHECK(!hs::owner_equal()(first, other));
  CHECK(hs::owner_equal()(first, hs::weak_ptr<int>(second)));
}

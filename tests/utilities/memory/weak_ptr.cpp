// weak_ptr and enable_shared_from_this: who knows an object without owning it.
#include "check.hpp"
#include "threads/together.hpp"

#include <headstart/memory.hpp>
#include <headstart/string_view.hpp>

namespace hs = headstart;

namespace {
struct person : hs::enable_shared_from_this<person> {
  int age = 3;
};
struct child : person {};
struct secret : private hs::enable_shared_from_this<secret> {
  int age = 4;
};
struct base {
  int value = 5;
};
struct derived : virtual base {};
} // namespace

static_assert(sizeof(hs::weak_ptr<int>) == 2 * sizeof(int *));
static_assert(!hs::is_convertible_v<hs::weak_ptr<int>, hs::shared_ptr<int>>);
static_assert(!hs::is_constructible_v<hs::weak_ptr<int>, int *>);
static_assert(hs::is_same_v<decltype(hs::weak_ptr(hs::shared_ptr<int>())),
                            hs::weak_ptr<int>>);

CONSTEXPR_20_TEST(memory, watcher_sees_the_end) {
  hs::weak_ptr<int> watcher;
  CHECK(watcher.expired() && watcher.lock() == nullptr);
  {
    const hs::shared_ptr<int> owner = hs::make_shared<int>(5);
    watcher = owner;
    CHECK_EQ(owner.use_count(), 1);
    CHECK_EQ(*watcher.lock(), 5);
    CHECK_EQ(*hs::shared_ptr<int>(watcher), 5);
    hs::weak_ptr<const int> second = watcher;
    CHECK_EQ(second.use_count(), 1);
    CHECK(second.owner_equal(owner));
    watcher.reset();
    CHECK(watcher.expired() && !second.expired());
    watcher = owner;
  }
  CHECK(watcher.expired() && watcher.lock() == nullptr);
  const hs::weak_ptr<int> moved = static_cast<hs::weak_ptr<int> &&>(watcher);
  CHECK_EQ(moved.use_count(), 0);
}

// The way to a virtual base leads through the object.
TEST(memory, watcher_of_a_virtual_base) {
  hs::shared_ptr<derived> owner = hs::make_shared<derived>();
  const hs::weak_ptr<derived> watcher = owner;
  const hs::weak_ptr<base> same = watcher;
  CHECK_EQ(same.lock()->value, 5);
  owner.reset();
  const hs::weak_ptr<base> late = watcher;
  CHECK(late.expired() && same.expired());
}

// Clang 11 and GCC 11 can't read a `mutable` member in a constant.
#if (defined(__clang__) && __clang_major__ < 12) || HEADSTART_GCC == 11
TEST(memory, object_gives_out_owners) {
#else
CONSTEXPR_20_TEST(memory, object_gives_out_owners) {
#endif
  const hs::shared_ptr<child> a(new child);
  const hs::shared_ptr<person> b = a->shared_from_this();
  CHECK(a == b && a.use_count() == 2);
  const hs::shared_ptr<const person> c = hs::make_shared<const child>();
  CHECK(c->shared_from_this() == c);
  CHECK(!c->weak_from_this().expired());
  hs::unique_ptr<person> sole(new person);
  const hs::shared_ptr<person> d = static_cast<hs::unique_ptr<person> &&>(sole);
  CHECK(d->shared_from_this() == d);
  // A copy has owners of its own, or none.
  person copy = *d;
  copy = *b;
  CHECK(copy.weak_from_this().expired());
  CHECK_EQ(hs::make_shared<secret>()->age, 4);
}

#if HEADSTART_EXCEPTIONS
TEST(memory, no_owner_of_what_has_ended) {
  const auto fails = [](auto f) {
    try {
      f();
    } catch (const hs::bad_weak_ptr &problem) {
      return hs::string_view(problem.what()) == "headstart::bad_weak_ptr";
    }
    return false;
  };
  CHECK(fails([] { return hs::shared_ptr<int>(hs::weak_ptr<int>()); }));
  person nobody;
  CHECK(fails([&] { return nobody.shared_from_this(); }));
}
#endif

namespace {
void come_and_go(const hs::shared_ptr<int> &owner,
                 const hs::weak_ptr<int> &watcher) {
  for (int i = 0; i < 20000; ++i) {
    const hs::shared_ptr<int> one = i % 2 == 0 ? owner : watcher.lock();
    const hs::weak_ptr<int> other = one;
    CHECK(other.lock() == one);
  }
}
} // namespace

// Each thread has owners and watchers of its own.
TEST(memory, threads_share_a_count) {
  int calls = 0;
  int object = 0;
  {
    const hs::shared_ptr<int> owner(&object, [&](const int *) { ++calls; });
    const hs::weak_ptr<int> watcher = owner;
    check::together(2, "owners in two threads", [&](int) {
      const hs::shared_ptr<int> mine = owner;
      come_and_go(mine, watcher);
    });
    CHECK_EQ(calls, 0);
  }
  CHECK_EQ(calls, 1);
}

CONSTEXPR_20_TEST(memory, watchers_are_exchanged) {
  const auto five = hs::make_shared<int>(5);
  const auto six = hs::make_shared<int>(6);
  hs::weak_ptr<int> a = five;
  hs::weak_ptr<int> b = six;
  swap(a, b);
  CHECK_EQ(*a.lock(), 6);
  CHECK(hs::owner_equal()(b, five) && !hs::owner_equal()(a, five));
}
CONSTEXPR_20_TEST(memory, says_that_the_object_has_ended) {
  const hs::bad_weak_ptr problem;
  const hs::exception &base = problem;
  CHECK_EQ(base.what()[0], 'h');
}

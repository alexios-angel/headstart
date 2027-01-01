// unique_ptr: who owns the object, and when it ends.
#include "check.hpp"

#include <headstart/memory.hpp>

namespace hs = headstart;

namespace {
struct animal {
  int *ended;
  HEADSTART_CONSTEXPR20 explicit animal(int *e) : ended(e) {}
  animal(const animal &) = delete;
  animal &operator=(const animal &) = delete;
  HEADSTART_CONSTEXPR20 virtual ~animal() { ++*ended; }
  [[nodiscard]] HEADSTART_CONSTEXPR20 virtual int legs() const { return 0; }
};
struct cat : animal {
  using animal::animal;
  // GCC 13 doesn't find it in a constant without a body.
  // NOLINTNEXTLINE(modernize-use-equals-default)
  HEADSTART_CONSTEXPR20 ~cat() override {}
  [[nodiscard]] HEADSTART_CONSTEXPR20 int legs() const override { return 4; }
};

/// Counts instead of ending anything.
struct counter {
  int *calls;
  constexpr void operator()(const int *) const { ++*calls; }
};
struct cannot_copy {
  int calls = 0;
  cannot_copy() = default;
  cannot_copy(cannot_copy &&) = default;
  cannot_copy &operator=(cannot_copy &&) = default;
  constexpr void operator()(const int *) { ++calls; }
};
struct unknown;
struct holder {
  hs::unique_ptr<unknown> later;
  ~holder();
};
} // namespace

static_assert(sizeof(hs::unique_ptr<int>) == sizeof(int *));
static_assert(sizeof(hs::unique_ptr<int[]>) == sizeof(int *));
static_assert(sizeof(hs::unique_ptr<int, counter>) == 2 * sizeof(int *));
static_assert(!__is_constructible(hs::unique_ptr<int>,
                                  const hs::unique_ptr<int> &));
static_assert(!__is_constructible(hs::unique_ptr<cat>, hs::unique_ptr<animal>));
static_assert(!__is_constructible(hs::unique_ptr<animal[]>,
                                  hs::unique_ptr<cat[]>));
static_assert(!__is_constructible(hs::unique_ptr<animal[]>, cat *));
static_assert(!__is_constructible(hs::unique_ptr<int>, hs::unique_ptr<int[]>));
static_assert(__is_constructible(hs::unique_ptr<const int[]>,
                                 hs::unique_ptr<int[]>));
static_assert(!__is_constructible(hs::unique_ptr<int, void (*)(int *)>));
static_assert(!__is_constructible(hs::unique_ptr<int, counter &>, int *,
                                  counter));

CONSTEXPR_20_TEST(unique_ptr, ends_its_object_once) {
  int ended = 0;
  {
    hs::unique_ptr<animal> first = hs::make_unique<cat>(&ended);
    CHECK_EQ(first->legs(), 4);
    CHECK_EQ((*first).legs(), 4);
    hs::unique_ptr<animal> second = hs::move(first);
    CHECK(!first);
    CHECK(second);
    CHECK_EQ(ended, 0);
  }
  CHECK_EQ(ended, 1);
}

CONSTEXPR_20_TEST(unique_ptr, ends_the_old_object_when_it_gets_another) {
  int ended = 0;
  auto pet = hs::make_unique<animal>(&ended);
  pet = hs::make_unique<animal>(&ended);
  CHECK_EQ(ended, 1);
  pet = hs::make_unique<cat>(&ended);
  CHECK_EQ(ended, 2);
  pet.reset(new cat(&ended));
  CHECK_EQ(ended, 3);
  pet = nullptr;
  CHECK_EQ(ended, 4);
  pet.reset();
  CHECK_EQ(ended, 4);
}

CONSTEXPR_20_TEST(unique_ptr, gives_its_object_away) {
  auto number = hs::make_unique<int>(5);
  int *plain = number.release();
  CHECK(number == nullptr);
  CHECK_EQ(*plain, 5);
  delete plain;
}

CONSTEXPR_20_TEST(unique_ptr, asks_a_deleter_of_its_own) {
  int object = 1;
  int calls = 0;
  {
    hs::unique_ptr<int, counter> one(&object, counter{&calls});
    hs::unique_ptr<int, counter> two = hs::move(one);
    CHECK_EQ(two.get_deleter().calls, &calls);
  }
  CHECK_EQ(calls, 1);
  {
    hs::unique_ptr<int, counter> empty(nullptr, counter{&calls});
  }
  CHECK_EQ(calls, 1);
}

CONSTEXPR_20_TEST(unique_ptr, can_refer_to_a_deleter) {
  int object = 1;
  cannot_copy deleter;
  {
    hs::unique_ptr<int, cannot_copy &> one(&object, deleter);
    CHECK_EQ(&one.get_deleter(), &deleter);
  }
  CHECK_EQ(deleter.calls, 1);
  hs::unique_ptr<int, cannot_copy> owner(&object, cannot_copy());
  owner.reset();
  CHECK_EQ(owner.get_deleter().calls, 1);
}

CONSTEXPR_20_TEST(unique_ptr, owns_arrays) {
  auto numbers = hs::make_unique<int[]>(3);
  CHECK_EQ(numbers[2], 0);
  numbers[2] = 7;
  hs::unique_ptr<const int[]> fixed = hs::move(numbers);
  CHECK_EQ(fixed[2], 7);
  fixed.reset(new int[1]{8});
  CHECK_EQ(fixed[0], 8);
  fixed.reset(nullptr);
  CHECK(!fixed);
  auto text = hs::make_unique_for_overwrite<char[]>(2);
  text[1] = 'x';
  CHECK_EQ(text[1], 'x');
}
struct made_explicitly {
  int value = 4;
  explicit made_explicitly() {} // NOLINT(modernize-use-equals-default)
};
TEST(unique_ptr, makes_arrays_with_an_explicit_constructor) {
  CHECK_EQ(hs::make_unique<made_explicitly[]>(2)[1].value, 4);
}

CONSTEXPR_20_TEST(unique_ptr, is_compared_like_its_pointer) {
  int numbers[2] = {};
  int calls = 0;
  using owner = hs::unique_ptr<int, counter>;
  owner first(&numbers[0], counter{&calls});
  owner second(&numbers[1], counter{&calls});
  owner none(nullptr, counter{&calls});
  CHECK(first == first);
  CHECK(first != second);
  CHECK(first < second);
  CHECK(second > first);
  CHECK(first <= second);
  CHECK(second >= first);
  CHECK(none == nullptr);
  CHECK(nullptr == none);
  CHECK(first != nullptr);
  CHECK(nullptr != first);
  swap(first, second);
  CHECK(second < first);
}

// The address of an object isn't known in a constant.
TEST(unique_ptr, has_the_hash_of_its_pointer) {
  const auto number = hs::make_unique<int>(5);
  CHECK_EQ(hs::hash<hs::unique_ptr<int>>()(number),
           hs::hash<int *>()(number.get()));
}

// A class can own one that it doesn't know yet. The end is written later.
namespace {
struct unknown {
  int value = 3;
};
holder::~holder() = default;
} // namespace
TEST(unique_ptr, takes_a_class_that_is_not_complete) {
  holder h{hs::make_unique<unknown>()};
  CHECK_EQ(h.later->value, 3);
}

CONSTEXPR_20_TEST(unique_ptr, takes_the_deleter_with_the_object) {
  int objects[2] = {};
  int first = 0;
  int second = 0;
  hs::unique_ptr<int, counter> a(&objects[0], counter{&first});
  hs::unique_ptr<int, counter> b(&objects[1], counter{&second});
  a = hs::move(b);
  CHECK_EQ(first, 1);
  a.reset();
  CHECK_EQ(first, 1);
  CHECK_EQ(second, 1);
}

namespace {
template <class T, class = void> inline constexpr bool has_star = false;
template <class T>
inline constexpr bool has_star<T, hs::void_t<decltype(*hs::declval<T>())>> =
    true;
/// Deleters for a base and for a class derived from it.
struct base {
  int number = 0;
};
struct derived : base {};
struct ends_base {
  HEADSTART_CONSTEXPR20 void operator()(base *object) const {
    object->number = -1;
  }
};
struct ends_derived : ends_base {
  int calls = 0;
};
} // namespace
static_assert(has_star<const hs::unique_ptr<int> &>);
static_assert(!has_star<hs::unique_ptr<void>>);
static_assert(!hs::is_constructible_v<hs::unique_ptr<int[]>, int (*)[]>);
// If a deleter is a reference, even a const owner gives it as it is.
static_assert(hs::is_same_v<
              ends_base &,
              decltype(hs::declval<const hs::unique_ptr<base, ends_base &> &>()
                           .get_deleter())>);

CONSTEXPR_20_TEST(unique_ptr, assigns_to_the_deleter_behind_a_reference) {
  derived object;
  base other;
  ends_base first;
  ends_derived second;
  hs::unique_ptr<base, ends_base &> a(&other, first);
  a = hs::unique_ptr<derived, ends_derived &>(&object, second);
  CHECK_EQ(other.number, -1);
  CHECK(a.get() == &object);
  CHECK_EQ(object.number, 0);
}

CONSTEXPR_TEST(memory, a_deleter_becomes_that_of_a_base) {
  const hs::default_delete<animal> one = hs::default_delete<cat>();
  const hs::default_delete<const int[]> row = hs::default_delete<int[]>();
  CHECK(sizeof(one) == 1 && sizeof(row) == 1);
}
CONSTEXPR_20_TEST(memory, unique_ptr_of_an_array_copies_its_deleter) {
  const hs::default_delete<int[]> deleter;
  const hs::unique_ptr<int[]> p(new int[2]{1, 2}, deleter);
  CHECK_EQ(p[1], 2);
}

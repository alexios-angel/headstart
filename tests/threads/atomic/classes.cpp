// Classes that are special in some way.
#include "check.hpp"

#include <headstart/atomic.hpp>

#include <cstring>

namespace hs = headstart;

namespace {

/// Three bytes between its members have no meaning.
struct with_padding {
  char letter;
  int number;
};

struct without_default {
  constexpr explicit without_default(int value) : number(value) {}
  int number;
};
/// Nobody can take its address with &.
struct hidden {
  int number;
  void operator&() const = delete;
  // GCC 10 needs it: it can't look at the bytes in a constant.
  [[maybe_unused]] friend constexpr bool operator==(const hidden &a,
                                                    const hidden &b) {
    return a.number == b.number;
  }
};

} // namespace

static_assert(!hs::is_constructible_v<hs::atomic<without_default>>);
static_assert(hs::is_constructible_v<hs::atomic<with_padding>>);

// Some compilers can't clear the padding. There an exchange may fail once, and
// has the right bytes then.
#if defined(__has_builtin)
#if __has_builtin(__builtin_clear_padding)
/// Fills an object, and its padding with such bytes.
static void fill(with_padding &object, char letter, int number, int padding) {
  std::memset(static_cast<void *>(&object), padding, sizeof(object));
  object.letter = letter;
  object.number = number;
}
static with_padding make(char letter, int number, int padding) {
  with_padding result;
  fill(result, letter, number, padding);
  return result;
}
TEST(atomic, padding_does_not_count) {
  hs::atomic<with_padding> value{make('a', 1, 0x55)};
  with_padding expected = make('a', 1, 0x77);
  CHECK(value.compare_exchange_strong(expected, make('b', 2, 0x11)));
  expected = make('b', 2, 0x22);
  CHECK(value.compare_exchange_strong(expected, make('c', 3, 0x33)));
  value.store(make('d', 4, 0x44));
  value.wait(make('c', 3, 0x33));
  expected = make('d', 4, 0);
  CHECK(value.compare_exchange_strong(expected, make('e', 5, 0)));
  CHECK(value.load().letter == 'e' && value.load().number == 5);
}
// Such bytes are in every object that no atomic has written.
TEST(atomic, padding_of_an_ordinary_object_does_not_count) {
  alignas(hs::atomic_ref<with_padding>::required_alignment) with_padding object;
  fill(object, 'a', 1, 0x55);
  const hs::atomic_ref<with_padding> value(object);
  with_padding expected;
  fill(expected, 'a', 1, 0x77);
  CHECK(value.compare_exchange_strong(expected, make('b', 2, 0x11)));
  CHECK(object.letter == 'b' && object.number == 2);

  fill(object, 'c', 3, 0x33);
  CHECK(!value.compare_exchange_weak(expected, make('d', 4, 0)));
  CHECK(expected.letter == 'c' && expected.number == 3);
  CHECK(value.compare_exchange_strong(expected, make('d', 4, 0)));
}
#endif
#endif

// The members differ, so this needs no cleared padding.
TEST(atomic, a_failed_exchange_tells_the_value_with_padding) {
  hs::atomic<with_padding> value{with_padding{'a', 1}};
  with_padding expected{'b', 1};
  CHECK(!value.compare_exchange_strong(expected, {'c', 3}));
  CHECK(expected.letter == 'a' && expected.number == 1);
  expected.number = 2;
  CHECK(!value.compare_exchange_weak(expected, {'c', 3}));
  CHECK(expected.letter == 'a' && expected.number == 1);
}

CONSTEXPR_TEST(atomic, a_class_without_a_default) {
  hs::atomic<without_default> value{without_default(3)};
  CHECK_EQ(value.load().number, 3);
  value = without_default(4);
  CHECK_EQ(value.exchange(without_default(5)).number, 4);
}

CONSTEXPR_TEST(atomic, a_class_that_hides_its_address) {
  hs::atomic<hidden> value{hidden{3}};
  value.store(hidden{4});
  hidden expected{4};
  CHECK(value.compare_exchange_strong(expected, hidden{5}));
  CHECK_EQ(value.exchange(hidden{6}).number, 5);
  CHECK_EQ(value.load().number, 6);
}

// Smart pointers for functions that put a pointer into one of their arguments.
#include "check.hpp"

#include <headstart/memory.hpp>
#include <headstart/utility.hpp>

namespace hs = headstart;

namespace {
/// As functions of C do it: says whether it worked, and gives the object.
HEADSTART_CONSTEXPR20 bool open(int **place, int value) {
  *place = value == 0 ? nullptr : new int(value);
  return value != 0;
}
/// Frees the old object, if it needs another one. Not with `delete *place`,
/// after which Visual Studio can't write to it in a constant.
HEADSTART_CONSTEXPR20 void reopen(int **place, int value) {
  const int *const old = *place;
  if (old != nullptr && *old != value) {
    *place = value == 0 ? nullptr : new int(value);
    delete old;
  }
}
/// The same for functions that know no types.
bool open_anything(void **place) {
  *place = new int(9);
  return true;
}

struct counting_deleter {
  int *calls;
  HEADSTART_CONSTEXPR20 void operator()(int *object) const {
    ++*calls;
    delete object;
  }
};
/// Has reset(), and no type that says what is in it.
struct handle {
  int *object = nullptr;
  int resets = 0;
  constexpr void reset() { object = nullptr; }
  constexpr void reset(int *other) {
    object = other;
    ++resets;
  }
};
} // namespace

CONSTEXPR_20_TEST(memory, out_ptr_gives_the_object_to_its_owner) {
  hs::unique_ptr<int> number(new int(1));
  CHECK(open(hs::out_ptr(number), 5));
  CHECK_EQ(*number, 5);
  CHECK(!open(hs::out_ptr(number), 0));
  CHECK(number == nullptr);
}

CONSTEXPR_20_TEST(memory, out_ptr_passes_the_rest_on) {
  int calls = 0;
  {
    hs::shared_ptr<int> number;
    // As a temporary, clang would end it before the out_ptr in a constant.
    const counting_deleter deleter{&calls};
    CHECK(open(hs::out_ptr(number, deleter), 5));
    CHECK_EQ(*number, 5);
    hs::unique_ptr<int, counting_deleter> other(nullptr,
                                                counting_deleter{&calls});
    CHECK(open(hs::out_ptr(other), 6));
    CHECK_EQ(*other, 6);
  }
  CHECK_EQ(calls, 2);
}

CONSTEXPR_20_TEST(memory, out_ptr_works_with_other_types) {
  int *plain = nullptr;
  CHECK(open(hs::out_ptr(plain), 5));
  CHECK_EQ(*plain, 5);
  handle own;
  CHECK(open(hs::out_ptr<int *>(own), 6));
  CHECK_EQ(own.resets, 1);
  CHECK_EQ(*own.object, 6);
  delete plain;
  delete own.object;
}

// A void ** can't be made of an int ** in a constant.
TEST(memory, out_ptr_can_be_a_pointer_to_anything) {
  hs::unique_ptr<int> number;
  CHECK(open_anything(hs::out_ptr(number)));
  CHECK_EQ(*number, 9);
}

CONSTEXPR_20_TEST(memory, inout_ptr_lets_a_function_exchange_the_object) {
  hs::unique_ptr<int> number(new int(1));
  int *const before = number.get();
  reopen(hs::inout_ptr(number), 1);
  CHECK_EQ(number.get(), before);
  reopen(hs::inout_ptr(number), 2);
  CHECK_EQ(*number, 2);
  reopen(hs::inout_ptr(number), 0);
  CHECK(number == nullptr);
  int *plain = new int(3);
  reopen(hs::inout_ptr(plain), 4);
  CHECK_EQ(*plain, 4);
  reopen(hs::inout_ptr(plain), 0);
  CHECK(plain == nullptr);
}

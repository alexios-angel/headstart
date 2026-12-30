// A value of any type.
#include "check.hpp"

#include <headstart/any.hpp>
#include <headstart/string.hpp>
#include <headstart/type_traits.hpp>
#include <headstart/utility.hpp>

namespace hs = headstart;

namespace {
struct cannot_copy {
  cannot_copy() = default;
  cannot_copy(const cannot_copy &) = delete;
};
struct nothing {};
constexpr const char *long_text = "a text that needs memory of its own";
} // namespace

static_assert(!hs::is_constructible_v<hs::any, cannot_copy>);
static_assert(hs::is_nothrow_move_constructible_v<hs::any>);
static_assert(sizeof(hs::any) == 3 * sizeof(void *));

CONSTEXPR_20_TEST(any, begins_with_nothing) {
  const hs::any a;
  CHECK(!a.has_value());
  CHECK(hs::any_cast<int>(&a) == nullptr);
  CHECK(hs::any_cast<int>(static_cast<const hs::any *>(nullptr)) == nullptr);
}

// GCC 11 can't say in a constant that two different tables aren't the same.
#if HEADSTART_GCC == 11
TEST(any, gives_nothing_for_another_type) {
#else
CONSTEXPR_20_TEST(any, gives_nothing_for_another_type) {
#endif
  const hs::any a = 5;
  CHECK(hs::any_cast<char>(&a) == nullptr);
  CHECK(hs::any_cast<const int>(&a) != nullptr);
}

CONSTEXPR_20_TEST(any, keeps_values_of_any_type) {
  hs::any a = 5;
  CHECK(a.has_value());
  CHECK_EQ(hs::any_cast<int>(a), 5);
  hs::any_cast<int &>(a) = 6;
  CHECK_EQ(*hs::any_cast<int>(&a), 6);
  a = hs::string(long_text);
  CHECK(hs::any_cast<const hs::string &>(a) == long_text);
  a = nothing{};
  CHECK(hs::any_cast<nothing>(&a) != nullptr);
  a.reset();
  CHECK(!a.has_value());
}

namespace {
struct boxed {
  int before;
  hs::any value;
};
template <class T> HEADSTART_CONSTEXPR20 boxed make_boxed(T value) {
  return {1, hs::any(value)};
}
} // namespace

// In a constant, GCC gives what a function returns another address than its
// constructor saw.
CONSTEXPR_20_TEST(any, is_returned_inside_of_another_object) {
  boxed a = make_boxed(3);
  CHECK_EQ(hs::any_cast<int>(a.value), 3);
  a = make_boxed(hs::string(long_text));
  CHECK(hs::any_cast<const hs::string &>(a.value) == long_text);
}
CONSTEXPR_20_TEST(any, copies_moves_and_swaps) {
  hs::any a = hs::string(long_text);
  hs::any b = a;
  CHECK(hs::any_cast<hs::string>(b) == long_text);
  CHECK(hs::any_cast<hs::string>(a) == long_text);
  hs::any c = hs::move(a);
  CHECK(!a.has_value());
  a = 3;
  a.swap(c);
  CHECK_EQ(hs::any_cast<int>(c), 3);
  c = a;
  swap(a, b);
  b = hs::move(c);
  CHECK(!c.has_value());
  CHECK(hs::any_cast<hs::string>(hs::move(b)) == long_text);
}

CONSTEXPR_20_TEST(any, makes_values_in_place) {
  hs::any a(hs::in_place_type<hs::string>, 3U, 'x');
  CHECK(hs::any_cast<hs::string>(a) == "xxx");
  CHECK(a.emplace<hs::string>({'a', 'b'}) == "ab");
  CHECK_EQ(a.emplace<int>(4), 4);
  CHECK_EQ(hs::any_cast<long>(hs::make_any<long>(7)), 7L);
  const hs::any b = hs::make_any<hs::string>({'c', 'd'});
  CHECK(hs::any_cast<const hs::string &>(b) == "cd");
}

#ifdef __cpp_rtti
TEST(any, says_its_type) {
  hs::any a;
  CHECK(a.type() == typeid(void));
  a = 2.5;
  CHECK(a.type() == typeid(double));
}
#endif
#if HEADSTART_EXCEPTIONS
TEST(any, throws_for_another_type) {
  const hs::any a = 5;
  bool thrown = false;
  try {
    static_cast<void>(hs::any_cast<long>(a));
  } catch (const hs::bad_any_cast &) {
    thrown = true;
  }
  CHECK(thrown);
}
#endif

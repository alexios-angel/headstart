// A copy or a move that throws on its way into an expected, an optional or a
// variant. Then there is no new object, and nothing may end that never began.
#include "check.hpp"

#include <headstart/expected.hpp>
#include <headstart/optional.hpp>
#include <headstart/variant.hpp>

namespace hs = headstart;

// All of this only runs, as only C++26 can throw in a constant.
#if HEADSTART_EXCEPTIONS
namespace {
int alive = 0;

/// Counts how many of them are alive. No copy of one can be made.
struct original {
  original() { ++alive; }
  original(const original & /*other*/) { throw 1; }
  original &operator=(const original &) = default;
  ~original() { --alive; }
};
/// Can't be made of an original either.
struct translation {
  explicit translation(const original & /*from*/) { throw 1; }
  translation(const translation & /*other*/) { ++alive; }
  translation &operator=(const translation &) = default;
  ~translation() { --alive; }
};

/// Whether no To can be made of this, and as many are alive as before.
template <class To, class From> bool fails_alone(From &&from) {
  const int before = alive;
  try {
    [[maybe_unused]] const To made(static_cast<From &&>(from));
  } catch (int) {
    return alive == before;
  }
  return false;
}
template <class To, class From> bool fail_alone(From &from) {
  const From &constant = from;
  return fails_alone<To>(constant) &&
         fails_alone<To>(static_cast<From &&>(from));
}
} // namespace

TEST(expected, no_value_ends_if_its_copy_fails) {
  hs::expected<original, int> from(hs::in_place);
  CHECK((fail_alone<hs::expected<original, int>>(from)));
  CHECK((fail_alone<hs::expected<translation, int>>(from)));
  CHECK_EQ(alive, 1);
}
TEST(expected, no_value_ends_if_the_copy_of_an_error_fails) {
  hs::expected<original, original> from(hs::unexpect);
  CHECK((fail_alone<hs::expected<original, original>>(from)));
  CHECK((fail_alone<hs::expected<translation, translation>>(from)));
  CHECK_EQ(alive, 1);
}
TEST(expected, nothing_ends_in_its_relatives_either) {
  hs::optional<original> maybe(hs::in_place);
  CHECK(fail_alone<hs::optional<original>>(maybe));
  CHECK(fail_alone<hs::optional<translation>>(maybe));
  hs::variant<int, original> one_of_two(hs::in_place_index<1>);
  CHECK((fail_alone<hs::variant<int, original>>(one_of_two)));
  CHECK_EQ(alive, 2);
}
#endif

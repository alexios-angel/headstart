// What a view keeps beside its range, for types that can't be assigned.
// needs: c++20
#include "../../check.hpp"

#include <headstart/ranges.hpp>
#include <headstart/type_traits.hpp>

namespace hs = headstart;

namespace {
/// Counts how many of it there are. Its move may fail if it isn't quiet.
template <bool Quiet> struct numbered {
  int *alive;
  int value;

  constexpr numbered(int &count, int n) : alive(&count), value(n) { ++*alive; }
  constexpr numbered(const numbered &other) noexcept(Quiet)
      : alive(other.alive), value(other.value) {
    ++*alive;
  }
  numbered &operator=(const numbered &) = delete;
  constexpr ~numbered() { --*alive; }
};
template <bool Quiet> using box = hs::detail::movable_box<numbered<Quiet>>;

template <bool Quiet> constexpr void assigns() {
  int alive = 0;
  {
    box<Quiet> a(hs::in_place, alive, 1);
    box<Quiet> b(hs::in_place, alive, 2);
    CHECK_EQ(alive, 2);
    const box<Quiet> &same = a;
    a = same;
    CHECK_EQ((*a).value, 1);
    a = b;
    CHECK_EQ((*a).value, 2);
    CHECK_EQ(alive, 2);
    box<Quiet> c(a);
    CHECK_EQ(alive, 3);
    (*c).value = 3;
    b = static_cast<box<Quiet> &&>(c);
    CHECK_EQ((*b).value, 3);
    CHECK_EQ((*a).value, 2);
    box<Quiet> &itself = b;
    b = static_cast<box<Quiet> &&>(itself);
    CHECK_EQ((*b).value, 3);
    CHECK_EQ(alive, 3);
  }
  CHECK_EQ(alive, 0);
}
CONSTEXPR_TEST(ranges, box_assigns_what_cant_be_assigned) {
  assigns<true>();
  assigns<false>();
}
#if HEADSTART_EXCEPTIONS
/// Its copy fails when somebody says so.
struct fails {
  int *alive;
  const bool *now;

  fails(int &count, const bool &when) : alive(&count), now(&when) { ++*alive; }
  fails(const fails &other) : alive(other.alive), now(other.now) {
    if (*now) {
      throw 1;
    }
    ++*alive;
  }
  fails &operator=(const fails &) = delete;
  ~fails() { --*alive; }
};
// Then there is none any more, and a copy of the box has none, too.
TEST(ranges, box_is_empty_when_a_copy_fails) {
  int alive = 0;
  bool now = false;
  {
    hs::detail::movable_box<fails> a(hs::in_place, alive, now);
    const hs::detail::movable_box<fails> b(hs::in_place, alive, now);
    now = true;
    bool failed = false;
    try {
      a = b;
    } catch (int) {
      failed = true;
    }
    CHECK(failed);
    CHECK_EQ(alive, 1);
    now = false;
    const hs::detail::movable_box<fails> c(a);
    CHECK_EQ(alive, 1);
    a = b;
    CHECK_EQ(alive, 2);
    a = c;
    CHECK_EQ(alive, 1);
  }
  CHECK_EQ(alive, 0);
}
#endif

static_assert(hs::is_nothrow_move_assignable_v<box<true>>);
static_assert(!hs::is_nothrow_move_assignable_v<box<false>>);
static_assert(sizeof(box<true>) == sizeof(numbered<true>));
static_assert(sizeof(hs::detail::movable_box<int>) == sizeof(int));
static_assert(hs::is_trivially_copyable_v<hs::detail::movable_box<int>>);
constexpr auto keeps_nothing = [](int) {};
static_assert(hs::is_trivially_copy_constructible_v<
              hs::detail::movable_box<hs::decay_t<decltype(keeps_nothing)>>>);
} // namespace

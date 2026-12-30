// needs: c++20
// Every concept answers like the one of std, for many kinds of types.
#include "check.hpp"

#include <headstart/concepts.hpp>

#if __has_include(<concepts>)
#include <compare>
#include <concepts>
#endif

#ifdef __cpp_lib_concepts
namespace hs = headstart;

namespace {

struct empty {};
struct only_moves {
  only_moves() = default;
  only_moves(only_moves &&) = default;
  only_moves &operator=(only_moves &&) = default;
};
struct stays {
  stays(const stays &) = delete;
  stays &operator=(const stays &) = delete;
};
struct compares {
  bool operator==(const compares &) const = default;
};
struct sorts {
  auto operator<=>(const sorts &) const = default;
};
struct base {};
struct derived : base {
  derived(); // because clang 16 to 18 crash on the question about aggregates
};
struct hidden : private base {};
struct from_int {
  explicit from_int(int);
};
struct calls {
  bool operator()(int, int) const;
  bool operator()(int) const;
};

template <class... Ts> struct types {};
using all =
    types<void, bool, int, const int, unsigned, double, int &, const int &,
          int &&, int *, const int *, int[3], int (&)[3], void(), void (*)(),
          empty, only_moves, stays, compares, sorts, base, derived, hidden,
          from_int, calls, only_moves &, const only_moves &, stays &, empty[2]>;

// The compiler names the types when an answer differs.
#define ONE(name)                                                              \
  template <class T> constexpr bool name##_agrees() {                          \
    static_assert(hs::name<T> == std::name<T>);                                \
    return true;                                                               \
  }                                                                            \
  template <class... Ts> constexpr bool name##_agrees(types<Ts...>) {          \
    return (name##_agrees<Ts>() && ...);                                       \
  }                                                                            \
  static_assert(name##_agrees(all()))
#define TWO(name)                                                              \
  template <class T, class U> constexpr bool name##_same() {                   \
    static_assert(hs::name<T, U> == std::name<T, U>);                          \
    return true;                                                               \
  }                                                                            \
  template <class T, class... Us> constexpr bool name##_row(types<Us...>) {    \
    return (name##_same<T, Us>() && ...);                                      \
  }                                                                            \
  template <class... Ts> constexpr bool name##_rows(types<Ts...>) {            \
    return (name##_row<Ts>(all()) && ...);                                     \
  }                                                                            \
  static_assert(name##_rows(all()))

ONE(integral);
ONE(signed_integral);
ONE(unsigned_integral);
ONE(floating_point);
ONE(destructible);
ONE(default_initializable);
ONE(move_constructible);
ONE(copy_constructible);
ONE(swappable);
ONE(equality_comparable);
ONE(totally_ordered);
ONE(movable);
ONE(copyable);
ONE(semiregular);
ONE(regular);
ONE(invocable);
TWO(same_as);
TWO(derived_from);
TWO(convertible_to);
TWO(common_reference_with);
TWO(common_with);
TWO(assignable_from);
TWO(constructible_from);
TWO(swappable_with);
TWO(equality_comparable_with);
TWO(totally_ordered_with);
TWO(invocable);
TWO(predicate);

static_assert(hs::relation<calls, int, int> == std::relation<calls, int, int>);
static_assert(hs::equivalence_relation<calls, int, long>);
static_assert(hs::strict_weak_order<calls, int, int>);
static_assert(hs::regular_invocable<calls, int>);

} // namespace
#endif

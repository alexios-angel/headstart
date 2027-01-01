// Every trait gives what the one of std gives, for many kinds of types.
#if defined(_MSC_VER)
#pragma warning(disable : 4239) // A trait of std itself hands a T && to a T &.
#endif
#include "check.hpp"

#include <headstart/type_traits.hpp>

#include <type_traits>

namespace hs = headstart;

namespace {

struct empty {};
struct with_member {
  int value;
};
struct with_text {
  with_text();
  with_text(const with_text &);
  with_text &operator=(const with_text &);
  ~with_text();
};
struct only_moves {
  only_moves() = default;
  only_moves(only_moves &&) noexcept {}
  only_moves &operator=(only_moves &&) noexcept { return *this; }
};
struct stays {
  explicit stays(int) {}
  stays(const stays &) = delete;
  stays &operator=(const stays &) = delete;
};
struct can_not_end {
  ~can_not_end() = delete;
};
struct may_throw {
  may_throw() {}
  may_throw(may_throw &&) noexcept(false) {}
  may_throw &operator=(may_throw &&) noexcept(false) { return *this; }
  ~may_throw() noexcept(false) {}
};
struct abstract {
  virtual void run() = 0;
  virtual ~abstract();
};
struct with_table {
  virtual void run();
};
struct child final : with_table {
  void run() override;
};
struct number_like {
  operator int() const;
};
union one_of {
  int a;
  float b;
};
enum plain { first };
enum class scoped : unsigned char { first };
enum signed_kind : long { lowest = -1 };

template <class... Ts> struct types {};
using all =
    types<void, const void, hs::nullptr_t, bool, char, signed char,
          unsigned char, wchar_t, char16_t, char32_t, short, unsigned short,
          int, unsigned, long, unsigned long, long long, unsigned long long,
          float, double, long double, const int, volatile int,
          const volatile int, int *, const int *, int *const, void *, int &,
          const int &, int &&, int[3], const int[3], int[], int[2][3],
          int (&)[3], void(), int(int), int(int, ...) const, void() noexcept,
          void() &, void() && noexcept, void (*)(), int (&)(int), int empty::*,
          int (empty::*)(), int (empty::*const)() const noexcept, empty,
          const empty, with_member, with_text, only_moves, stays, can_not_end,
          may_throw, abstract, with_table, child, number_like, one_of, plain,
          scoped, signed_kind, empty[2], with_text[2]>;

// ONE(name): the trait of one type is the same as that of std.
#define ONE(name)                                                              \
  template <class... Ts> constexpr bool name##_agrees(types<Ts...>) {          \
    return ((hs::name<Ts>::value == std::name<Ts>::value &&                    \
             hs::name##_v<Ts> == std::name##_v<Ts>) &&                         \
            ...);                                                              \
  }                                                                            \
  static_assert(name##_agrees(all()))
#define TYPE(name)                                                             \
  template <class... Ts> constexpr bool name##_agrees(types<Ts...>) {          \
    return ((std::is_same_v<hs::name##_t<Ts>, std::name##_t<Ts>> &&            \
             std::is_same_v<typename hs::name<Ts>::type,                       \
                            typename std::name<Ts>::type>) &&                  \
            ...);                                                              \
  }                                                                            \
  static_assert(name##_agrees(all()))

ONE(is_void);
ONE(is_null_pointer);
ONE(is_integral);
ONE(is_floating_point);
ONE(is_array);
ONE(is_enum);
ONE(is_union);
ONE(is_class);
ONE(is_function);
ONE(is_pointer);
ONE(is_lvalue_reference);
ONE(is_rvalue_reference);
ONE(is_member_object_pointer);
ONE(is_member_function_pointer);
ONE(is_fundamental);
ONE(is_arithmetic);
ONE(is_scalar);
ONE(is_object);
ONE(is_compound);
ONE(is_reference);
ONE(is_member_pointer);
ONE(is_const);
ONE(is_volatile);
ONE(is_empty);
ONE(is_polymorphic);
ONE(is_abstract);
ONE(is_final);
ONE(is_aggregate);
ONE(is_signed);
ONE(is_unsigned);
ONE(is_default_constructible);
ONE(is_trivially_default_constructible);
ONE(is_nothrow_default_constructible);
ONE(is_copy_constructible);
ONE(is_trivially_copy_constructible);
ONE(is_nothrow_copy_constructible);
ONE(is_move_constructible);
ONE(is_trivially_move_constructible);
ONE(is_nothrow_move_constructible);
ONE(is_copy_assignable);
ONE(is_trivially_copy_assignable);
ONE(is_nothrow_copy_assignable);
ONE(is_move_assignable);
ONE(is_trivially_move_assignable);
ONE(is_nothrow_move_assignable);
ONE(is_destructible);
ONE(is_trivially_destructible);
ONE(is_nothrow_destructible);
ONE(is_swappable);
ONE(is_nothrow_swappable);
ONE(has_virtual_destructor);
ONE(rank);
ONE(extent);
ONE(is_invocable);
ONE(is_nothrow_invocable);

TYPE(remove_const);
TYPE(remove_volatile);
TYPE(remove_cv);
TYPE(add_const);
TYPE(add_volatile);
TYPE(add_cv);
TYPE(remove_reference);
TYPE(add_lvalue_reference);
TYPE(add_rvalue_reference);
TYPE(remove_pointer);
TYPE(add_pointer);
TYPE(remove_extent);
TYPE(remove_all_extents);
TYPE(decay);

// Two types at once: each one of the first with each one of the second.
// The compiler names both when an answer differs.
#define SAME(name) static_assert(hs::name<T, U> == std::name<T, U>)
template <class T, class U> constexpr bool pair_agrees() {
  SAME(is_same_v);
  SAME(is_convertible_v);
  SAME(is_constructible_v);
  SAME(is_nothrow_constructible_v);
  SAME(is_trivially_constructible_v);
  SAME(is_assignable_v);
  SAME(is_nothrow_assignable_v);
  SAME(is_trivially_assignable_v);
  SAME(is_base_of_v);
  SAME(is_swappable_with_v);
  SAME(is_nothrow_swappable_with_v);
  SAME(is_invocable_v);
  return true;
}
template <class T, class... Us> constexpr bool pairs_agree(types<Us...>) {
  return (pair_agrees<T, Us>() && ...);
}
using some =
    types<void, int, const int, int &, const int &, int &&, double, int *,
          const int *, void *, hs::nullptr_t, int[3], void(), int (*)(int),
          number_like, with_text, only_moves, with_table, child, scoped>;
template <class... Ts> constexpr bool all_pairs_agree(types<Ts...>) {
  return (pairs_agree<Ts>(some()) && ...);
}
static_assert(all_pairs_agree(some()));

} // namespace

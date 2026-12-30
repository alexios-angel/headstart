#ifndef HEADSTART_DETAIL_OPERATIONS_HPP
#define HEADSTART_DETAIL_OPERATIONS_HPP

#include "decay.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The operators of the language as objects, to hand them to a function: `less`
/// for <, `plus` for +. Without a type they take any two values.
namespace headstart {
inline namespace HEADSTART_ABI {

// NOLINTBEGIN(bugprone-macro-parentheses): these are types and operators.
#define HEADSTART_OPERATION(name, result, sign)                                \
  template <class T = void> struct name {                                      \
    [[nodiscard]] constexpr result operator()(const T &a, const T &b) const    \
        noexcept(noexcept(a sign b)) {                                         \
      return a sign b;                                                         \
    }                                                                          \
  };                                                                           \
  template <> struct name<void> {                                              \
    using is_transparent = void;                                               \
    template <class T, class U>                                                \
    [[nodiscard]] constexpr auto operator()(T &&a, U &&b) const                \
        noexcept(noexcept(static_cast<T &&>(a) sign static_cast<U &&>(b)))     \
            -> decltype(static_cast<T &&>(a) sign static_cast<U &&>(b)) {      \
      return static_cast<T &&>(a) sign static_cast<U &&>(b);                   \
    }                                                                          \
  }
#define HEADSTART_OPERATION_OF_ONE(name, result, sign)                         \
  template <class T = void> struct name {                                      \
    [[nodiscard]] constexpr result operator()(const T &a) const                \
        noexcept(noexcept(sign a)) {                                           \
      return sign a;                                                           \
    }                                                                          \
  };                                                                           \
  template <> struct name<void> {                                              \
    using is_transparent = void;                                               \
    template <class T>                                                         \
    [[nodiscard]] constexpr auto operator()(T &&a) const                       \
        noexcept(noexcept(sign static_cast<T &&>(a)))                          \
            -> decltype(sign static_cast<T &&>(a)) {                           \
      return sign static_cast<T &&>(a);                                        \
    }                                                                          \
  }

// NOLINTEND(bugprone-macro-parentheses)

HEADSTART_OPERATION(plus, T, +);
HEADSTART_OPERATION(minus, T, -);
HEADSTART_OPERATION(multiplies, T, *);
HEADSTART_OPERATION(divides, T, /);
HEADSTART_OPERATION(modulus, T, %);
HEADSTART_OPERATION_OF_ONE(negate, T, -);

HEADSTART_OPERATION(equal_to, bool, ==);
HEADSTART_OPERATION(not_equal_to, bool, !=);
HEADSTART_OPERATION(less, bool, <);
HEADSTART_OPERATION(greater, bool, >);
HEADSTART_OPERATION(less_equal, bool, <=);
HEADSTART_OPERATION(greater_equal, bool, >=);

HEADSTART_OPERATION(logical_and, bool, &&);
HEADSTART_OPERATION(logical_or, bool, ||);
HEADSTART_OPERATION_OF_ONE(logical_not, bool, !);

HEADSTART_OPERATION(bit_and, T, &);
HEADSTART_OPERATION(bit_or, T, |);
HEADSTART_OPERATION(bit_xor, T, ^);
HEADSTART_OPERATION_OF_ONE(bit_not, T, ~);

/// Gives back what it gets.
struct identity {
  using is_transparent = void;
  template <class T>
  [[nodiscard]] constexpr T &&operator()(T &&value) const noexcept {
    return static_cast<T &&>(value);
  }
};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

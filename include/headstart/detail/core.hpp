#ifndef HEADSTART_DETAIL_CORE_HPP
#define HEADSTART_DETAIL_CORE_HPP

#include "size.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The few traits and functions that nearly every header needs. They are public
/// names of <type_traits> and <utility>, kept apart because a container that
/// needs ten of them should not read three hundred.

namespace headstart {
inline namespace HEADSTART_ABI {

#ifdef __SIZEOF_INT128__
namespace detail {
__extension__ using int128 = __int128;
__extension__ using uint128 = unsigned __int128;
} // namespace detail
#endif

/// A value as a type.
template <class T, T Value> struct integral_constant {
  static constexpr T value = Value;
  using value_type = T;
  using type = integral_constant;
  constexpr operator value_type() const noexcept { return Value; }
  constexpr value_type operator()() const noexcept { return Value; }
};
template <bool Value> using bool_constant = integral_constant<bool, Value>;
using true_type = bool_constant<true>;
using false_type = bool_constant<false>;

/// Whether two types are one and the same.
#if HEADSTART_MSVC
template <class T, class U> inline constexpr bool is_same_v = false;
template <class T> inline constexpr bool is_same_v<T, T> = true;
#else
template <class T, class U> inline constexpr bool is_same_v = __is_same(T, U);
#endif

/// Has a member `type` only if the condition holds, so that an overload
/// disappears otherwise.
template <bool Condition, class T = void> struct enable_if {};
template <class T> struct enable_if<true, T> {
  using type = T;
};
template <bool Condition, class T = void>
using enable_if_t = typename enable_if<Condition, T>::type;

namespace detail {
/// What an `if` makes of the answer of a function. The answer may be an
/// optional or a shared_ptr, and it may have operators of its own, so nothing
/// else should be done with it before.
template <class T> constexpr bool truth(T &&answer) {
  return static_cast<bool>(static_cast<T &&>(answer));
}
/// The answer of a comparison whose type has to turn into bool by itself.
constexpr bool as_bool(bool answer) noexcept { return answer; }

template <bool> struct choose {
  template <class T, class> using type = T;
};
template <> struct choose<false> {
  template <class, class U> using type = U;
};
template <class> inline constexpr bool always_false = false;
} // namespace detail

/// The first type if the condition holds, else the second.
template <bool Condition, class T, class U>
using conditional_t = typename detail::choose<Condition>::template type<T, U>;

template <class T> struct type_identity {
  using type = T;
};
template <class T> using type_identity_t = typename type_identity<T>::type;
template <class...> using void_t = void;

template <class T> struct remove_reference {
  using type = T;
};
template <class T> struct remove_reference<T &> {
  using type = T;
};
template <class T> struct remove_reference<T &&> {
  using type = T;
};
template <class T>
using remove_reference_t = typename remove_reference<T>::type;

template <class T> struct remove_cv {
  using type = T;
};
template <class T> struct remove_cv<const T> {
  using type = T;
};
template <class T> struct remove_cv<volatile T> {
  using type = T;
};
template <class T> struct remove_cv<const volatile T> {
  using type = T;
};
template <class T> using remove_cv_t = typename remove_cv<T>::type;

/// The type itself, without reference, const and volatile.
template <class T> struct remove_cvref {
#if HEADSTART_HAS_BUILTIN(__remove_cvref)
  using type = __remove_cvref(T);
#else
  using type = remove_cv_t<remove_reference_t<T>>;
#endif
};
template <class T> using remove_cvref_t = typename remove_cvref<T>::type;

template <class T> inline constexpr bool is_lvalue_reference_v = false;
template <class T> inline constexpr bool is_lvalue_reference_v<T &> = true;

namespace detail {
/// The last parameter of a function that takes everything, like swap(a, b). No
/// argument fits it. A call without a namespace may find the function of std as
/// well, because one of its arguments has to do with both: a std::vector of our
/// pairs, for example. The one with this parameter then is the second choice,
/// and the call isn't ambiguous.
template <class> class never;
} // namespace detail

/// Says that an object may be moved from.
template <class T, class... Never>
[[nodiscard]] constexpr remove_reference_t<T> &&
move(T &&value, detail::never<Never>...) noexcept {
  return static_cast<remove_reference_t<T> &&>(value);
}

/// Passes an argument on as it came: a temporary stays one.
template <class T, class... Never>
[[nodiscard]] constexpr T &&forward(remove_reference_t<T> &value,
                                    detail::never<Never>...) noexcept {
  return static_cast<T &&>(value);
}
template <class T, class... Never>
[[nodiscard]] constexpr T &&forward(remove_reference_t<T> &&value,
                                    detail::never<Never>...) noexcept {
  static_assert(!is_lvalue_reference_v<T>,
                "headstart::forward: a temporary can't become an lvalue");
  return static_cast<T &&>(value);
}

namespace detail {
template <class T, class = void> struct add_reference {
  using lvalue = T;
  using rvalue = T;
};
template <class T> struct add_reference<T, void_t<T &>> {
  using lvalue = T &;
  using rvalue = T &&;
};
} // namespace detail

/// A value of any type, for expressions that are never evaluated.
template <class T>
typename detail::add_reference<T>::rvalue declval() noexcept {
  static_assert(detail::always_false<T>,
                "headstart::declval is only for unevaluated expressions");
}

/// Whether T can be made of these arguments, and whether it can throw.
template <class T, class... Args>
inline constexpr bool is_constructible_v = __is_constructible(T, Args...);
#if HEADSTART_GCC == 10
namespace detail {
template <class T, bool, class... Args>
inline constexpr bool constructs_quietly = noexcept(T(declval<Args>()...));
template <class T, class... Args>
inline constexpr bool constructs_quietly<T, false, Args...> = false;
template <class T, size_t N, class... Args>
inline constexpr bool constructs_quietly<T[N], true, Args...> =
    constructs_quietly<T, __is_constructible(T)> &&
    (constructs_quietly<T, __is_constructible(T, Args), Args> && ...);
} // namespace detail
template <class T, class... Args>
inline constexpr bool is_nothrow_constructible_v =
    detail::constructs_quietly<T, __is_constructible(T, Args...), Args...>;
#else
template <class T, class... Args>
inline constexpr bool is_nothrow_constructible_v =
    __is_nothrow_constructible(T, Args...);
#endif
template <class T>
inline constexpr bool is_nothrow_move_constructible_v =
    is_nothrow_constructible_v<T, typename detail::add_reference<T>::rvalue>;

/// Whether a From is taken where a To is wanted.
#if HEADSTART_HAS_BUILTIN(__is_convertible)
template <class From, class To>
inline constexpr bool is_convertible_v = __is_convertible(From, To);
#elif HEADSTART_MSVC || defined(__clang__)
template <class From, class To>
inline constexpr bool is_convertible_v = __is_convertible_to(From, To);
#else
namespace detail {
template <class To> void take(To) noexcept;
template <class From, class To, class = void>
inline constexpr bool converts = false;
// Nothing converts to what no function can return: an array or a function.
template <class From, class To>
inline constexpr bool converts<From, To,
                               decltype(static_cast<To (*)()>(nullptr),
                                        detail::take<To>(declval<From>()))> =
    true;
template <class T>
inline constexpr bool is_void_type =
    __is_same(const volatile T, const volatile void);
} // namespace detail
template <class From, class To>
inline constexpr bool is_convertible_v =
    detail::converts<From, To> ||
    (detail::is_void_type<From> && detail::is_void_type<To>);
#endif

/// Where an object is, also if its type has an operator & of its own.
template <class T, class... Never>
[[nodiscard]] constexpr T *addressof(T &value,
                                     detail::never<Never>...) noexcept {
  return __builtin_addressof(value);
}
template <class T, class... Never>
const T *addressof(const T &&, detail::never<Never>...) = delete;

/// Whether the compiler works out a constant right now.
[[nodiscard]] constexpr bool is_constant_evaluated() noexcept {
  return __builtin_is_constant_evaluated();
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

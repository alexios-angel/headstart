#ifndef HEADSTART_TYPE_TRAITS_HPP
#define HEADSTART_TYPE_TRAITS_HPP

#include "detail/arithmetic.hpp"
#include "detail/common_type.hpp"
#include "detail/destructible.hpp"
#include "detail/invoke.hpp"
#include "detail/swap.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Questions about types, and types made of other types, as in <type_traits>.
/// Each question has two forms: `is_empty_v<T>` is a bool, and `is_empty<T>` a
/// type with the member `value`.

namespace headstart {
inline namespace HEADSTART_ABI {

// HEADSTART_TRAIT(name, value) makes both forms of a question about one type,
// HEADSTART_STRUCT(name) only the second one.
#define HEADSTART_STRUCT(name)                                                 \
  template <class T> struct name : bool_constant<name##_v<T>> {}
#define HEADSTART_TRAIT(name, ...)                                             \
  template <class T> inline constexpr bool name##_v = __VA_ARGS__;             \
  template <class T> struct name : bool_constant<__VA_ARGS__> {}

// What kind of type it is.

HEADSTART_TRAIT(is_void, is_same_v<remove_cv_t<T>, void>);
HEADSTART_TRAIT(is_null_pointer, is_same_v<remove_cv_t<T>, nullptr_t>);
/// All types of whole numbers, also bool, characters and __int128.
HEADSTART_TRAIT(is_integral, detail::is_integer<remove_cv_t<T>>);
HEADSTART_TRAIT(is_floating_point, detail::is_float<remove_cv_t<T>>);
HEADSTART_TRAIT(is_enum, __is_enum(T));
HEADSTART_TRAIT(is_union, __is_union(T));
HEADSTART_TRAIT(is_class, __is_class(T));
HEADSTART_STRUCT(is_function);
HEADSTART_STRUCT(is_const);
HEADSTART_STRUCT(is_volatile);
HEADSTART_STRUCT(is_reference);
HEADSTART_STRUCT(is_lvalue_reference);

HEADSTART_TRAIT(is_rvalue_reference,
                is_reference_v<T> && !is_lvalue_reference_v<T>);

#if HEADSTART_KIND_BUILTINS
HEADSTART_TRAIT(is_pointer, __is_pointer(T));
HEADSTART_TRAIT(is_member_pointer, __is_member_pointer(T));
HEADSTART_TRAIT(is_member_function_pointer, __is_member_function_pointer(T));
HEADSTART_TRAIT(is_member_object_pointer, __is_member_object_pointer(T));
HEADSTART_TRAIT(is_array, __is_array(T));
/// An array whose length is known, such as int[3].
HEADSTART_TRAIT(is_bounded_array, __is_bounded_array(T));
HEADSTART_TRAIT(is_unbounded_array, __is_unbounded_array(T));
HEADSTART_TRAIT(is_scoped_enum, __is_scoped_enum(T));
HEADSTART_TRAIT(is_object, __is_object(T));
#else
namespace detail {
template <class T> inline constexpr bool is_plain_pointer = false;
template <class T> inline constexpr bool is_plain_pointer<T *> = true;
template <class T> inline constexpr bool is_plain_member_pointer = false;
template <class T, class Class>
inline constexpr bool is_plain_member_pointer<T Class::*> = true;
template <class T> inline constexpr bool is_plain_member_function = false;
template <class T, class Class>
inline constexpr bool is_plain_member_function<T Class::*> = is_function_v<T>;
template <class T, bool = __is_enum(T)>
inline constexpr bool is_enum_class =
    !is_convertible_v<T, __underlying_type(T)>;
template <class T> inline constexpr bool is_enum_class<T, false> = false;
} // namespace detail
HEADSTART_TRAIT(is_pointer, detail::is_plain_pointer<remove_cv_t<T>>);
HEADSTART_TRAIT(is_member_pointer,
                detail::is_plain_member_pointer<remove_cv_t<T>>);
HEADSTART_TRAIT(is_member_function_pointer,
                detail::is_plain_member_function<remove_cv_t<T>>);
HEADSTART_TRAIT(is_member_object_pointer,
                is_member_pointer_v<T> && !is_member_function_pointer_v<T>);
template <class T> inline constexpr bool is_bounded_array_v = false;
template <class T, size_t N>
inline constexpr bool is_bounded_array_v<T[N]> = true;
HEADSTART_STRUCT(is_bounded_array);
template <class T> inline constexpr bool is_unbounded_array_v = false;
template <class T> inline constexpr bool is_unbounded_array_v<T[]> = true;
HEADSTART_STRUCT(is_unbounded_array);
HEADSTART_TRAIT(is_array, is_bounded_array_v<T> || is_unbounded_array_v<T>);
HEADSTART_TRAIT(is_scoped_enum, detail::is_enum_class<T>);
HEADSTART_TRAIT(is_object, !is_function_v<T> && !is_reference_v<T> &&
                               !is_same_v<remove_cv_t<T>, void>);
#endif

// Kinds of types, several at once.

HEADSTART_TRAIT(is_arithmetic, is_integral_v<T> || is_floating_point_v<T>);
template <class T>
inline constexpr bool is_fundamental_v =
    is_arithmetic_v<T> || is_void_v<T> || is_null_pointer_v<T>;
HEADSTART_STRUCT(is_fundamental);
HEADSTART_TRAIT(is_compound, !is_fundamental_v<T>);
template <class T>
inline constexpr bool is_scalar_v =
    is_arithmetic_v<T> || __is_enum(T) || is_pointer_v<T> ||
    is_member_pointer_v<T> || is_null_pointer_v<T>;
HEADSTART_STRUCT(is_scalar);

template <class T> struct remove_extent {
  using type = T;
};
template <class T> struct remove_extent<T[]> {
  using type = T;
};
template <class T, size_t N> struct remove_extent<T[N]> {
  using type = T;
};
template <class T> using remove_extent_t = typename remove_extent<T>::type;
/// The type of a single element, also if the array has arrays in it.
template <class T> struct remove_all_extents {
  using type = T;
};
template <class T> struct remove_all_extents<T[]> : remove_all_extents<T> {};
template <class T, size_t N>
struct remove_all_extents<T[N]> : remove_all_extents<T> {};
template <class T>
using remove_all_extents_t = typename remove_all_extents<T>::type;

// What a type can do.

template <class T>
inline constexpr bool is_trivial_v =
    __is_trivially_copyable(T) &&
    __is_trivially_constructible(remove_all_extents_t<T>);
HEADSTART_STRUCT(is_trivial);
HEADSTART_TRAIT(is_trivially_copyable, __is_trivially_copyable(T));
HEADSTART_TRAIT(is_standard_layout, __is_standard_layout(T));
HEADSTART_TRAIT(is_pod, is_trivial_v<T> &&__is_standard_layout(T));
HEADSTART_TRAIT(is_empty, __is_empty(T));
HEADSTART_TRAIT(is_polymorphic, __is_polymorphic(T));
HEADSTART_TRAIT(is_abstract, __is_abstract(T));
HEADSTART_TRAIT(is_final, __is_final(T));
HEADSTART_TRAIT(is_aggregate, __is_aggregate(remove_cv_t<T>));
HEADSTART_TRAIT(has_virtual_destructor, __has_virtual_destructor(T));
/// Whether equal values are always equal bytes, so that memcmp can compare
/// them.
HEADSTART_TRAIT(has_unique_object_representations,
                __has_unique_object_representations(remove_cv_t<T>));

namespace detail {
template <class T, bool = is_arithmetic_v<T>>
inline constexpr bool is_below_zero = static_cast<T>(-1) < static_cast<T>(0);
template <class T> inline constexpr bool is_below_zero<T, false> = false;
template <class T> using lvalue = typename add_reference<T>::lvalue;
template <class T> using rvalue = typename add_reference<T>::rvalue;
} // namespace detail
HEADSTART_TRAIT(is_signed, detail::is_below_zero<remove_cv_t<T>>);
HEADSTART_TRAIT(is_unsigned, is_arithmetic_v<T> && !is_signed_v<T>);

// How it is made, assigned and destroyed.

template <class T, class... Args>
struct is_constructible : bool_constant<is_constructible_v<T, Args...>> {};
template <class T, class... Args>
struct is_nothrow_constructible
    : bool_constant<is_nothrow_constructible_v<T, Args...>> {};
template <class T, class... Args>
inline constexpr bool is_trivially_constructible_v =
    __is_trivially_constructible(T, Args...);
template <class T, class... Args>
struct is_trivially_constructible
    : bool_constant<is_trivially_constructible_v<T, Args...>> {};
template <class T, class U>
inline constexpr bool is_assignable_v = __is_assignable(T, U);
template <class T, class U>
struct is_assignable : bool_constant<is_assignable_v<T, U>> {};
template <class T, class U>
inline constexpr bool is_nothrow_assignable_v =
    __is_assignable(T, U) && detail::assigns_quietly<T, U>;
template <class T, class U>
struct is_nothrow_assignable : bool_constant<is_nothrow_assignable_v<T, U>> {};
template <class T, class U>
inline constexpr bool is_trivially_assignable_v =
    __is_trivially_assignable(T, U);
template <class T, class U>
struct is_trivially_assignable
    : bool_constant<is_trivially_assignable_v<T, U>> {};

HEADSTART_TRAIT(is_default_constructible, __is_constructible(T));
HEADSTART_TRAIT(is_nothrow_default_constructible,
                is_nothrow_constructible_v<T>);
HEADSTART_TRAIT(is_trivially_default_constructible,
                __is_trivially_constructible(T));
HEADSTART_TRAIT(is_copy_constructible,
                __is_constructible(T, detail::lvalue<const T>));
HEADSTART_TRAIT(is_nothrow_copy_constructible,
                is_nothrow_constructible_v<T, detail::lvalue<const T>>);
HEADSTART_TRAIT(is_trivially_copy_constructible,
                __is_trivially_constructible(T, detail::lvalue<const T>));
HEADSTART_TRAIT(is_move_constructible,
                __is_constructible(T, detail::rvalue<T>));
HEADSTART_STRUCT(is_nothrow_move_constructible);
HEADSTART_TRAIT(is_trivially_move_constructible,
                __is_trivially_constructible(T, detail::rvalue<T>));
HEADSTART_TRAIT(is_copy_assignable,
                __is_assignable(detail::lvalue<T>, detail::lvalue<const T>));
HEADSTART_TRAIT(
    is_nothrow_copy_assignable,
    is_nothrow_assignable_v<detail::lvalue<T>, detail::lvalue<const T>>);
HEADSTART_TRAIT(is_trivially_copy_assignable,
                __is_trivially_assignable(detail::lvalue<T>,
                                          detail::lvalue<const T>));
HEADSTART_TRAIT(is_move_assignable,
                __is_assignable(detail::lvalue<T>, detail::rvalue<T>));
HEADSTART_TRAIT(is_nothrow_move_assignable,
                is_nothrow_assignable_v<detail::lvalue<T>, detail::rvalue<T>>);
HEADSTART_TRAIT(is_trivially_move_assignable,
                __is_trivially_assignable(detail::lvalue<T>,
                                          detail::rvalue<T>));

HEADSTART_STRUCT(is_destructible);
HEADSTART_STRUCT(is_nothrow_destructible);
#if HEADSTART_HAS_BUILTIN(__is_trivially_destructible) || HEADSTART_MSVC
HEADSTART_TRAIT(is_trivially_destructible, __is_trivially_destructible(T));
#else
HEADSTART_TRAIT(is_trivially_destructible,
                is_destructible_v<T> &&__has_trivial_destructor(T));
#endif

HEADSTART_STRUCT(is_swappable);
HEADSTART_STRUCT(is_nothrow_swappable);
template <class T, class U>
struct is_swappable_with : bool_constant<is_swappable_with_v<T, U>> {};
template <class T, class U>
struct is_nothrow_swappable_with
    : bool_constant<is_nothrow_swappable_with_v<T, U>> {};

// How two types belong together.

template <class T, class U> struct is_same : bool_constant<is_same_v<T, U>> {};
/// Whether Derived is a class made from Base, or is Base itself.
template <class Base, class Derived>
inline constexpr bool is_base_of_v = __is_base_of(Base, Derived);
template <class Base, class Derived>
struct is_base_of : bool_constant<is_base_of_v<Base, Derived>> {};
template <class From, class To>
struct is_convertible : bool_constant<is_convertible_v<From, To>> {};

#if HEADSTART_HAS_BUILTIN(__is_nothrow_convertible)
template <class From, class To>
inline constexpr bool is_nothrow_convertible_v =
    __is_nothrow_convertible(From, To);
#else
namespace detail {
template <class From, class To, bool = is_convertible_v<From, To>>
inline constexpr bool converts_quietly =
    noexcept(detail::want<To>(declval<From>()));
template <class From, class To>
inline constexpr bool converts_quietly<From, To, false> = false;
} // namespace detail
template <class From, class To>
inline constexpr bool is_nothrow_convertible_v =
    detail::converts_quietly<From, To,
                             is_convertible_v<From, To> && !is_void_v<To>> ||
    (is_void_v<From> && is_void_v<To>);
#endif
template <class From, class To>
struct is_nothrow_convertible
    : bool_constant<is_nothrow_convertible_v<From, To>> {};

#if HEADSTART_HAS_BUILTIN(__is_layout_compatible) || HEADSTART_MSVC
/// Whether both types begin with the same members in the same places.
template <class T, class U>
inline constexpr bool is_layout_compatible_v = __is_layout_compatible(T, U);
template <class T, class U>
struct is_layout_compatible : bool_constant<is_layout_compatible_v<T, U>> {};
#endif
#if HEADSTART_HAS_BUILTIN(__is_pointer_interconvertible_base_of) ||            \
    HEADSTART_MSVC
/// Whether a pointer to Derived is as good as one to its Base.
template <class Base, class Derived>
inline constexpr bool is_pointer_interconvertible_base_of_v =
    __is_pointer_interconvertible_base_of(Base, Derived);
template <class Base, class Derived>
struct is_pointer_interconvertible_base_of
    : bool_constant<is_pointer_interconvertible_base_of_v<Base, Derived>> {};
#endif
#if HEADSTART_HAS_BUILTIN(__builtin_is_virtual_base_of)
template <class Base, class Derived>
inline constexpr bool is_virtual_base_of_v =
    __builtin_is_virtual_base_of(Base, Derived);
template <class Base, class Derived>
struct is_virtual_base_of : bool_constant<is_virtual_base_of_v<Base, Derived>> {
};
#endif
#if HEADSTART_HAS_BUILTIN(__builtin_is_implicit_lifetime)
/// Whether objects of the type begin to live as soon as there are bytes.
HEADSTART_TRAIT(is_implicit_lifetime, __builtin_is_implicit_lifetime(T));
#endif
#if HEADSTART_HAS_BUILTIN(__reference_constructs_from_temporary)
/// Whether a reference made from a U would hold on to something that is gone
/// at once.
template <class T, class U>
inline constexpr bool reference_constructs_from_temporary_v =
    __reference_constructs_from_temporary(T, U);
template <class T, class U>
struct reference_constructs_from_temporary
    : bool_constant<reference_constructs_from_temporary_v<T, U>> {};
#endif
#if HEADSTART_HAS_BUILTIN(__reference_converts_from_temporary)
template <class T, class U>
inline constexpr bool reference_converts_from_temporary_v =
    __reference_converts_from_temporary(T, U);
template <class T, class U>
struct reference_converts_from_temporary
    : bool_constant<reference_converts_from_temporary_v<T, U>> {};
#endif

template <class F, class... Args>
struct is_invocable : bool_constant<is_invocable_v<F, Args...>> {};
template <class F, class... Args>
struct is_nothrow_invocable
    : bool_constant<is_nothrow_invocable_v<F, Args...>> {};
template <class R, class F, class... Args>
struct is_invocable_r : bool_constant<is_invocable_r_v<R, F, Args...>> {};
template <class R, class F, class... Args>
struct is_nothrow_invocable_r
    : bool_constant<is_nothrow_invocable_r_v<R, F, Args...>> {};

// Several questions as one. The later ones are only asked if they still matter.

template <class...> struct conjunction : true_type {};
template <class T> struct conjunction<T> : T {};
template <class T, class... Rest>
struct conjunction<T, Rest...>
    : conditional_t<bool(T::value), conjunction<Rest...>, T> {};
/// Whether all of them hold.
template <class... T>
inline constexpr bool conjunction_v = conjunction<T...>::value;
template <class...> struct disjunction : false_type {};
template <class T> struct disjunction<T> : T {};
template <class T, class... Rest>
struct disjunction<T, Rest...>
    : conditional_t<bool(T::value), T, disjunction<Rest...>> {};
/// Whether at least one of them holds.
template <class... T>
inline constexpr bool disjunction_v = disjunction<T...>::value;
template <class T> inline constexpr bool negation_v = !bool(T::value);
HEADSTART_STRUCT(negation);

#undef HEADSTART_TRAIT
#undef HEADSTART_STRUCT

// Numbers about types.

template <class T>
inline constexpr size_t alignment_of_v = alignof(remove_reference_t<T>);
template <class T>
struct alignment_of : integral_constant<size_t, alignment_of_v<T>> {};
/// How many pairs of brackets an array has: 2 for int[3][4].
template <class T> inline constexpr size_t rank_v = 0;
template <class T> inline constexpr size_t rank_v<T[]> = rank_v<T> + 1;
template <class T, size_t N>
inline constexpr size_t rank_v<T[N]> = rank_v<T> + 1;
template <class T> struct rank : integral_constant<size_t, rank_v<T>> {};
/// The number in one of these brackets, 0 if there is none.
template <class T, unsigned Bracket = 0>
inline constexpr size_t extent_v = extent_v<remove_extent_t<T>, Bracket - 1>;
template <class T> inline constexpr size_t extent_v<T, 0> = 0;
template <class T, size_t N> inline constexpr size_t extent_v<T[N], 0> = N;
template <class T, unsigned Bracket = 0>
struct extent : integral_constant<size_t, extent_v<T, Bracket>> {};

// Types made of other types. HEADSTART_MAKE(name, type) defines both forms.

#define HEADSTART_MAKE(name, ...)                                              \
  template <class T> struct name {                                             \
    using type = __VA_ARGS__;                                                  \
  };                                                                           \
  template <class T> using name##_t = typename name<T>::type
HEADSTART_MAKE(add_const, const T);
HEADSTART_MAKE(add_volatile, volatile T);
HEADSTART_MAKE(add_cv, const volatile T);
HEADSTART_MAKE(add_lvalue_reference, detail::lvalue<T>);
HEADSTART_MAKE(add_rvalue_reference, detail::rvalue<T>);
HEADSTART_MAKE(add_pointer, typename detail::add_star<T>::type);
#undef HEADSTART_MAKE

template <class T> struct remove_const {
  using type = T;
};
template <class T> struct remove_const<const T> {
  using type = T;
};
template <class T> using remove_const_t = typename remove_const<T>::type;
template <class T> struct remove_volatile {
  using type = T;
};
template <class T> struct remove_volatile<volatile T> {
  using type = T;
};
template <class T> using remove_volatile_t = typename remove_volatile<T>::type;

namespace detail {
template <class T> struct target {};
template <class T> struct target<T *> {
  using type = T;
};
} // namespace detail
/// What a pointer points to. Other types stay as they are.
template <class T>
struct remove_pointer
    : conditional_t<is_pointer_v<T>, detail::target<remove_cv_t<T>>,
                    type_identity<T>> {};
template <class T> using remove_pointer_t = typename remove_pointer<T>::type;

template <bool Condition, class T, class U> struct conditional {
  using type = conditional_t<Condition, T, U>;
};

namespace detail {
template <class T, bool = __is_enum(T)> struct underlying {
  using type = __underlying_type(T);
};
template <class T> struct underlying<T, false> {};
} // namespace detail
/// The type of whole numbers behind an enum.
template <class T> struct underlying_type : detail::underlying<T> {};
template <class T> using underlying_type_t = typename underlying_type<T>::type;

namespace detail {
template <class T>
inline constexpr bool has_sign_pair =
    (is_integral_v<T> && !is_same_v<remove_cv_t<T>, bool>) || __is_enum(T);
} // namespace detail
/// The whole number of the same size that can be negative.
template <class T> struct make_signed {
  static_assert(detail::has_sign_pair<T>,
                "make_signed is for whole numbers, not for bool");
  using type =
      detail::copy_cv<T, typename detail::sign_pair<remove_cv_t<T>>::with_sign>;
};
template <class T> using make_signed_t = typename make_signed<T>::type;
/// The whole number of the same size that can't be negative.
template <class T> struct make_unsigned {
  static_assert(detail::has_sign_pair<T>,
                "make_unsigned is for whole numbers, not for bool");
  using type =
      detail::copy_cv<T,
                      typename detail::sign_pair<remove_cv_t<T>>::without_sign>;
};
template <class T> using make_unsigned_t = typename make_unsigned<T>::type;

namespace detail {
/// The largest power of two up to the size, but not above that of long double.
template <size_t Size>
inline constexpr size_t default_alignment =
    Size >= alignof(long double)
        ? alignof(long double)
        : (Size >= 8 ? 8 : (Size >= 4 ? 4 : (Size >= 2 ? 2 : 1)));
template <class... Sizes>
constexpr size_t largest(size_t first, Sizes... rest) {
  ((first = first < rest ? rest : first), ...);
  return first;
}
} // namespace detail
/// Bytes for an object that is made later. Since C++23 an array of bytes with
/// `alignas` is the better way.
template <size_t Size, size_t Alignment = detail::default_alignment<Size>>
struct aligned_storage {
  struct type {
    alignas(Alignment) unsigned char data[Size];
  };
};
template <size_t Size, size_t Alignment = detail::default_alignment<Size>>
using aligned_storage_t = typename aligned_storage<Size, Alignment>::type;
template <size_t Size, class... T> struct aligned_union {
  static constexpr size_t alignment_value = detail::largest(alignof(T)...);
  using type = typename aligned_storage<detail::largest(Size, sizeof(T)...),
                                        alignment_value>::type;
};
template <size_t Size, class... T>
using aligned_union_t = typename aligned_union<Size, T...>::type;

#if HEADSTART_HAS_BUILTIN(__builtin_is_pointer_interconvertible_with_class)
/// Whether a pointer to the object is as good as one to this member.
template <class Class, class T>
constexpr bool
is_pointer_interconvertible_with_class(T Class::*member) noexcept {
  return __builtin_is_pointer_interconvertible_with_class(member);
}
#endif
#if HEADSTART_HAS_BUILTIN(__builtin_is_corresponding_member)
/// Whether both members are in the same place of the parts that both classes
/// have in common.
template <class A, class B, class T, class U>
constexpr bool is_corresponding_member(T A::*a, U B::*b) noexcept {
  return __builtin_is_corresponding_member(a, b);
}
#endif
#if HEADSTART_HAS_BUILTIN(__builtin_is_within_lifetime) &&                     \
    HEADSTART_STANDARD > 202302L
/// Whether the object still lives, or already.
template <class T> consteval bool is_within_lifetime(const T *object) noexcept {
  return __builtin_is_within_lifetime(object);
}
#endif

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

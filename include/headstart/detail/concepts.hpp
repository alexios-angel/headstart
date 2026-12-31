#ifndef HEADSTART_DETAIL_CONCEPTS_HPP
#define HEADSTART_DETAIL_CONCEPTS_HPP

#include "arithmetic.hpp"
#include "common_type.hpp"
#include "destructible.hpp"
#include "invoke.hpp"
#include "swap.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The concepts of <concepts>. They need C++20; in C++17 this header has
/// nothing in it.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
template <class T, class U>
#if HEADSTART_MSVC
concept same_way = is_same_v<T, U>;
#else
concept same_way = __is_same(T, U);
#endif

template <class T> using read_only = const remove_reference_t<T> &;
/// T &, or T itself for void.
template <class T> using seen = typename add_reference<T>::lvalue;
} // namespace detail

/// Two names of one type.
template <class T, class U>
concept same_as = detail::same_way<T, U> && detail::same_way<U, T>;
/// A class made from Base, or Base itself. Private bases don't count.
template <class T, class Base>
concept derived_from =
    __is_base_of(Base, T) &&
    is_convertible_v<const volatile T *, const volatile Base *>;
template <class From, class To>
concept convertible_to = is_convertible_v<From, To> &&
                         requires { static_cast<To>(declval<From>()); };

template <class T, class U>
concept common_reference_with =
    same_as<common_reference_t<T, U>, common_reference_t<U, T>> &&
    convertible_to<T, common_reference_t<T, U>> &&
    convertible_to<U, common_reference_t<T, U>>;
template <class T, class U>
concept common_with =
    same_as<common_type_t<T, U>, common_type_t<U, T>> &&
    requires {
      static_cast<common_type_t<T, U>>(declval<T>());
      static_cast<common_type_t<T, U>>(declval<U>());
    } && common_reference_with<detail::seen<const T>, detail::seen<const U>> &&
    common_reference_with<
        detail::seen<common_type_t<T, U>>,
        common_reference_t<detail::seen<const T>, detail::seen<const U>>>;

template <class T>
concept integral = detail::is_integer<remove_cv_t<T>>;
template <class T>
concept signed_integral = integral<T> && static_cast<T>(-1) < static_cast<T>(0);
template <class T>
concept unsigned_integral = integral<T> && !signed_integral<T>;
template <class T>
concept floating_point = detail::is_float<remove_cv_t<T>>;

template <class T, class U>
concept assignable_from =
    is_lvalue_reference_v<T> &&
    common_reference_with<detail::read_only<T>, detail::read_only<U>> &&
    requires(T object, U &&value) {
      { object = static_cast<U &&>(value) } -> same_as<T>;
    };

template <class T>
concept destructible = is_nothrow_destructible_v<T>;
template <class T, class... Args>
concept constructible_from = destructible<T> && __is_constructible(T, Args...);
template <class T>
concept default_initializable = constructible_from<T> && requires {
  T{};
  ::new T;
};
template <class T>
concept move_constructible = constructible_from<T, T> && convertible_to<T, T>;
template <class T>
concept copy_constructible =
    move_constructible<T> && constructible_from<T, T &> &&
    convertible_to<T &, T> && constructible_from<T, const T &> &&
    convertible_to<const T &, T> && constructible_from<T, const T> &&
    convertible_to<const T, T>;

namespace ranges {
namespace detail_swap {
// It hides the general one, because only a type's own is wanted here.
#if HEADSTART_GCC && __GNUC__ < 12
template <class T> void swap(T &, T &) = delete;
#else
void swap() = delete;
#endif
template <class T>
concept is_class_or_enum = __is_class(T) || __is_union(T) || __is_enum(T);
template <class T, class U>
concept swaps_itself = (is_class_or_enum<remove_cvref_t<T>> ||
                        is_class_or_enum<remove_cvref_t<U>>) &&
                       requires(T &&a, U &&b) {
                         swap(static_cast<T &&>(a), static_cast<U &&>(b));
                       };
template <class T>
concept moves =
    is_lvalue_reference_v<T> && move_constructible<remove_reference_t<T>> &&
    assignable_from<T, remove_reference_t<T>>;

struct swapper {
  template <class T, class U>
    requires swaps_itself<T, U>
  constexpr void operator()(T &&a, U &&b) const
      noexcept(noexcept(swap(static_cast<T &&>(a), static_cast<U &&>(b)))) {
    swap(static_cast<T &&>(a), static_cast<U &&>(b));
  }
  template <class T, class U, size_t N>
    requires(!swaps_itself<T (&)[N], U (&)[N]>) &&
            requires(const swapper &self, T &a, U &b) { self(a, b); }
  constexpr void operator()(T (&a)[N], U (&b)[N]) const
      noexcept(noexcept((*this)(*a, *b))) {
    for (size_t i = 0; i < N; ++i) {
      (*this)(a[i], b[i]);
    }
  }
  template <class T>
    requires(!swaps_itself<T &, T &>) && moves<T &>
  constexpr void operator()(T &a, T &b) const
      noexcept(is_nothrow_move_constructible_v<T> &&
               detail::assigns_quietly<T &, T>) {
    T old(static_cast<T &&>(a));
    a = static_cast<T &&>(b);
    b = static_cast<T &&>(old);
  }
};
} // namespace detail_swap
inline namespace functions {
/// Exchanges two values, or the elements of two arrays, with the swap of their
/// type if it has one.
inline constexpr detail_swap::swapper swap{};
} // namespace functions
} // namespace ranges

template <class T>
concept swappable = requires(T &a, T &b) { ranges::swap(a, b); };
template <class T, class U>
concept swappable_with = common_reference_with<T, U> && requires(T &&a, U &&b) {
  ranges::swap(static_cast<T &&>(a), static_cast<T &&>(a));
  ranges::swap(static_cast<U &&>(b), static_cast<U &&>(b));
  ranges::swap(static_cast<T &&>(a), static_cast<U &&>(b));
  ranges::swap(static_cast<U &&>(b), static_cast<T &&>(a));
};

namespace detail {
template <class T>
concept yes_or_no = convertible_to<T, bool>;
template <class T>
concept boolean_testable = yes_or_no<T> && requires(T &&value) {
  { !static_cast<T &&>(value) } -> yes_or_no;
};
template <class T, class U>
concept equality_comparable_both_ways =
    requires(read_only<T> a, read_only<U> b) {
      { a == b } -> boolean_testable;
      { a != b } -> boolean_testable;
      { b == a } -> boolean_testable;
      { b != a } -> boolean_testable;
    };
template <class T, class U>
concept ordered_both_ways = requires(read_only<T> a, read_only<U> b) {
  { a < b } -> boolean_testable;
  { a > b } -> boolean_testable;
  { a <= b } -> boolean_testable;
  { a >= b } -> boolean_testable;
  { b < a } -> boolean_testable;
  { b > a } -> boolean_testable;
  { b <= a } -> boolean_testable;
  { b >= a } -> boolean_testable;
};
/// Whether two types have a type in common to which both can be converted for
/// a comparison, also if they can only be moved.
template <class T, class U,
          class Common = common_reference_t<const T &, const U &>>
concept comparison_common_type_with_impl =
    same_as<common_reference_t<const T &, const U &>,
            common_reference_t<const U &, const T &>> &&
    requires {
      requires convertible_to<const T &, const Common &> ||
                   convertible_to<T, const Common &>;
      requires convertible_to<const U &, const Common &> ||
                   convertible_to<U, const Common &>;
    };
template <class T, class U>
concept comparison_common_type_with =
    comparison_common_type_with_impl<remove_cvref_t<T>, remove_cvref_t<U>>;
} // namespace detail

template <class T>
concept equality_comparable = detail::equality_comparable_both_ways<T, T>;
template <class T, class U>
concept equality_comparable_with =
    equality_comparable<T> && equality_comparable<U> &&
    detail::comparison_common_type_with<T, U> &&
    equality_comparable<
        common_reference_t<detail::read_only<T>, detail::read_only<U>>> &&
    detail::equality_comparable_both_ways<T, U>;
template <class T>
concept totally_ordered =
    equality_comparable<T> && detail::ordered_both_ways<T, T>;
template <class T, class U>
concept totally_ordered_with =
    totally_ordered<T> && totally_ordered<U> &&
    equality_comparable_with<T, U> &&
    totally_ordered<
        common_reference_t<detail::read_only<T>, detail::read_only<U>>> &&
    detail::ordered_both_ways<T, U>;

/// An object that can be moved and swapped.
template <class T>
concept movable =
    !is_reference_v<T> && !is_function_v<T> && move_constructible<T> &&
    assignable_from<T &, T> && swappable<T>;
template <class T>
concept copyable =
    copy_constructible<T> && movable<T> && assignable_from<T &, T &> &&
    assignable_from<T &, const T &> && assignable_from<T &, const T>;
template <class T>
concept semiregular = copyable<T> && default_initializable<T>;
/// A type that behaves like int: made from nothing, copied, compared.
template <class T>
concept regular = semiregular<T> && equality_comparable<T>;

template <class F, class... Args>
concept invocable = requires(F &&function, Args &&...args) {
  detail::invoke(static_cast<F &&>(function), static_cast<Args &&>(args)...);
};
/// An invocable that gives the same result for the same arguments.
template <class F, class... Args>
concept regular_invocable = invocable<F, Args...>;
template <class F, class... Args>
concept predicate = regular_invocable<F, Args...> &&
                    detail::boolean_testable<invoke_result_t<F, Args...>>;
template <class R, class T, class U>
concept relation = predicate<R, T, T> && predicate<R, U, U> &&
                   predicate<R, T, U> && predicate<R, U, T>;
template <class R, class T, class U>
concept equivalence_relation = relation<R, T, U>;
/// A relation that sorts, such as <.
template <class R, class T, class U>
concept strict_weak_order = relation<R, T, U>;

} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif

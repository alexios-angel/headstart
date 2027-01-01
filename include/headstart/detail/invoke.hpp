#ifndef HEADSTART_DETAIL_INVOKE_HPP
#define HEADSTART_DETAIL_INVOKE_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Calling anything that can be called: functions, objects with an operator (),
/// and pointers to members with the object as the first argument.

namespace headstart {
inline namespace HEADSTART_ABI {

template <class T> class reference_wrapper;

namespace detail {

template <class T> inline constexpr bool is_wrapped_reference = false;
template <class T>
inline constexpr bool is_wrapped_reference<reference_wrapper<T>> = true;

/// How the first argument names the object that a member of Class belongs to:
/// it is the object (0), a reference_wrapper (1) or a pointer (2).
template <class Class, class T>
inline constexpr int object_kind =
    (is_same_v<Class, T> || __is_base_of(Class, T)) ? 0
    : is_wrapped_reference<T>                       ? 1
                                                    : 2;
template <int> struct member_object {
  template <class T> static constexpr T &&get(T &&object) noexcept {
    return static_cast<T &&>(object);
  }
};
template <> struct member_object<1> {
  template <class T>
  static constexpr auto get(T &&object) noexcept -> decltype(object.get()) {
    return object.get();
  }
};
template <> struct member_object<2> {
  template <class T>
  static constexpr auto
  get(T &&object) noexcept(noexcept(*static_cast<T &&>(object)))
      -> decltype(*static_cast<T &&>(object)) {
    return *static_cast<T &&>(object);
  }
};
/// The object of a class, or of one that is derived from it, that the argument
/// names.
template <class Class, class T,
          class Way = member_object<object_kind<Class, remove_cvref_t<T>>>>
constexpr auto
object_of(T &&object) noexcept(noexcept(Way::get(static_cast<T &&>(object))))
    -> decltype(Way::get(static_cast<T &&>(object))) {
  return Way::get(static_cast<T &&>(object));
}

/// Calls function(args...), or a member of the first argument if the function
/// is a pointer to a member. New compilers have a builtin for it, but that
/// knows only the reference_wrapper of std.
template <class F, class... Args>
constexpr auto invoke(F &&function, Args &&...args) noexcept(
    noexcept(static_cast<F &&>(function)(static_cast<Args &&>(args)...)))
    -> decltype(static_cast<F &&>(function)(static_cast<Args &&>(args)...)) {
  return static_cast<F &&>(function)(static_cast<Args &&>(args)...);
}
template <class Member, class Class, class T, class... Args>
constexpr auto
invoke(Member Class::*member, T &&object, Args &&...args) noexcept(
    noexcept((detail::object_of<Class>(static_cast<T &&>(object)).*
              member)(static_cast<Args &&>(args)...)))
    -> decltype((detail::object_of<Class>(static_cast<T &&>(object)).*
                 member)(static_cast<Args &&>(args)...)) {
  return (detail::object_of<Class>(static_cast<T &&>(object)).*
          member)(static_cast<Args &&>(args)...);
}
template <class Member, class Class, class T>
constexpr auto invoke(Member Class::*member, T &&object) noexcept(
    noexcept(detail::object_of<Class>(static_cast<T &&>(object)).*member))
    -> decltype(detail::object_of<Class>(static_cast<T &&>(object)).*member) {
  // With a name, because in a constant Visual Studio can't write to a member
  // of what a function gives.
  auto &&owner = detail::object_of<Class>(static_cast<T &&>(object));
  return static_cast<decltype(owner)>(owner).*member;
}

template <class, class F, class... Args> struct invoke_traits {
  static constexpr bool can = false;
  static constexpr bool nothrow = false;
};
template <class F, class... Args>
struct invoke_traits<
    void_t<decltype(detail::invoke(declval<F>(), declval<Args>()...))>, F,
    Args...> {
  using type = decltype(detail::invoke(declval<F>(), declval<Args>()...));
  static constexpr bool can = true;
  static constexpr bool nothrow =
      noexcept(detail::invoke(declval<F>(), declval<Args>()...));
};

template <class T> void want(type_identity_t<T>) noexcept;
template <class T> T give() noexcept;

/// Whether what a call gives may stand for an R. For void everything may.
template <class R, class From, class = void> struct result_fits {
  static constexpr bool can = is_same_v<remove_cv_t<R>, void>;
  static constexpr bool nothrow = can;
};
template <class R, class From>
struct result_fits<R, From, decltype(detail::want<R>(detail::give<From>()))> {
  static constexpr bool can = true;
  static constexpr bool nothrow =
      noexcept(detail::want<R>(detail::give<From>()));
};
template <class R, class Traits, bool = Traits::can>
struct call_fits : result_fits<R, typename Traits::type> {};
template <class R, class Traits> struct call_fits<R, Traits, false> {
  static constexpr bool can = false;
  static constexpr bool nothrow = false;
};

/// Calls a function and makes an R of what it gives, or nothing for void.
template <class R, class F, class... Args>
constexpr R invoke_as(F &&function, Args &&...args) {
  if constexpr (is_same_v<remove_cv_t<R>, void>) {
    static_cast<void>(detail::invoke(static_cast<F &&>(function),
                                     static_cast<Args &&>(args)...));
  } else {
    return detail::invoke(static_cast<F &&>(function),
                          static_cast<Args &&>(args)...);
  }
}
} // namespace detail

/// Whether F can be called with these arguments.
template <class F, class... Args>
inline constexpr bool is_invocable_v =
    detail::invoke_traits<void, F, Args...>::can;
/// Whether such a call never throws.
template <class F, class... Args>
inline constexpr bool is_nothrow_invocable_v =
    detail::invoke_traits<void, F, Args...>::nothrow;
/// Whether F can be called and gives something that can become an R.
template <class R, class F, class... Args>
inline constexpr bool is_invocable_r_v =
    detail::call_fits<R, detail::invoke_traits<void, F, Args...>>::can;
template <class R, class F, class... Args>
inline constexpr bool is_nothrow_invocable_r_v =
    is_nothrow_invocable_v<F, Args...> &&
    detail::call_fits<R, detail::invoke_traits<void, F, Args...>>::nothrow;

/// The type that a call gives. It has no member `type` if F can't be called so.
template <class F, class... Args>
struct invoke_result : detail::invoke_traits<void, F, Args...> {};
template <class F, class... Args>
using invoke_result_t = typename detail::invoke_traits<void, F, Args...>::type;

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

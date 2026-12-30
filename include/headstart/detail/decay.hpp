#ifndef HEADSTART_DETAIL_DECAY_HPP
#define HEADSTART_DETAIL_DECAY_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
// Not the compiler's __is_pointer: libstdc++ takes this name for itself, after
// which clang doesn't know it any more.
template <class T> inline constexpr bool is_plain_pointer = false;
template <class T> inline constexpr bool is_plain_pointer<T *> = true;
} // namespace detail

template <class T> class reference_wrapper;

#if HEADSTART_KIND_BUILTINS
template <class T> inline constexpr bool is_const_v = __is_const(T);
template <class T> inline constexpr bool is_volatile_v = __is_volatile(T);
template <class T> inline constexpr bool is_reference_v = __is_reference(T);
template <class T> inline constexpr bool is_function_v = __is_function(T);
namespace detail {
template <class T> struct add_star {
  using type = __add_pointer(T);
};
} // namespace detail
/// What becomes of a type when it is passed by value: arrays and functions
/// become pointers, references and const go.
template <class T> struct decay {
  using type = __decay(T);
};
#else
template <class T> inline constexpr bool is_const_v = false;
template <class T> inline constexpr bool is_const_v<const T> = true;
template <class T> inline constexpr bool is_volatile_v = false;
template <class T> inline constexpr bool is_volatile_v<volatile T> = true;
template <class T> inline constexpr bool is_reference_v = false;
template <class T> inline constexpr bool is_reference_v<T &> = true;
template <class T> inline constexpr bool is_reference_v<T &&> = true;
#if HEADSTART_MSVC
#pragma warning(push)
#pragma warning(disable : 4180) // A const function: that is what is asked here.
#endif
/// Of all types, only functions and references don't become const.
template <class T>
inline constexpr bool is_function_v =
    !is_const_v<const T> && !is_reference_v<T>;
#if HEADSTART_MSVC
#pragma warning(pop)
#endif

namespace detail {
template <class T, class = void> struct add_star {
  using type = T;
};
template <class T> struct add_star<T, void_t<remove_reference_t<T> *>> {
  using type = remove_reference_t<T> *;
};
template <class T, bool = is_function_v<T>> struct decay_plain {
  using type = remove_cv_t<T>;
};
template <class T> struct decay_plain<T, true> : add_star<T> {};
template <class T> struct decay_plain<T[], false> {
  using type = T *;
};
template <class T, size_t N> struct decay_plain<T[N], false> {
  using type = T *;
};
} // namespace detail
template <class T> struct decay : detail::decay_plain<remove_reference_t<T>> {};
#endif
template <class T> using decay_t = typename decay<T>::type;

namespace detail {
/// T with the const, and with the const and volatile of another type.
template <class From, class T>
using copy_const = conditional_t<is_const_v<From>, const T, T>;
template <class From, class T>
using copy_cv = conditional_t<is_volatile_v<From>, volatile copy_const<From, T>,
                              copy_const<From, T>>;
} // namespace detail

/// T & in place of a reference_wrapper<T>. Other types stay as they are.
template <class T> struct unwrap_reference {
  using type = T;
};
template <class T> struct unwrap_reference<reference_wrapper<T>> {
  using type = T &;
};
template <class T>
using unwrap_reference_t = typename unwrap_reference<T>::type;
template <class T> struct unwrap_ref_decay : unwrap_reference<decay_t<T>> {};
template <class T>
using unwrap_ref_decay_t = typename unwrap_ref_decay<T>::type;

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

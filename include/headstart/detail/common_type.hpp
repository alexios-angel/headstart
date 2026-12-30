#ifndef HEADSTART_DETAIL_COMMON_TYPE_HPP
#define HEADSTART_DETAIL_COMMON_TYPE_HPP

#include "decay.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The type, or the reference, that several types have in common.

namespace headstart {
inline namespace HEADSTART_ABI {

/// The type to which all of these can be converted, as with `a ? b : c`.
/// Specialise it for your own types.
template <class... T> struct common_type {};
template <class... T> using common_type_t = typename common_type<T...>::type;

namespace detail {
template <class T, class U>
using ternary = decltype(false ? declval<T (&)()>()() : declval<U (&)()>()());

template <class T, class U, class = void> struct common_by_const_reference {};
template <class T, class U>
struct common_by_const_reference<T, U, void_t<ternary<const T &, const U &>>> {
  using type = remove_cvref_t<ternary<const T &, const U &>>;
};
template <class T, class U, class = void>
struct common_decayed : common_by_const_reference<T, U> {};
template <class T, class U>
struct common_decayed<T, U,
                      void_t<decltype(false ? declval<T>() : declval<U>())>> {
  using type = decay_t<decltype(false ? declval<T>() : declval<U>())>;
};
/// A type that isn't decayed is asked for again without its reference, so that
/// the specialisations of users are found.
template <class T, class U, class A = decay_t<T>, class B = decay_t<U>>
struct common_of_two : common_type<A, B> {};
template <class T, class U>
struct common_of_two<T, U, T, U> : common_decayed<T, U> {};
template <class, class...> struct common_of_many {};
template <class T, class U, class... Rest>
struct common_of_many<void_t<common_type_t<T, U>>, T, U, Rest...>
    : common_type<common_type_t<T, U>, Rest...> {};
} // namespace detail

template <class T> struct common_type<T> : common_type<T, T> {};
template <class T, class U>
struct common_type<T, U> : detail::common_of_two<T, U> {};
template <class T, class U, class V, class... Rest>
struct common_type<T, U, V, Rest...>
    : detail::common_of_many<void, T, U, V, Rest...> {};

/// Specialise it to say which reference your types have in common.
template <class T, class U, template <class> class, template <class> class>
struct basic_common_reference {};
template <class... T> struct common_reference {};
template <class... T>
using common_reference_t = typename common_reference<T...>::type;

namespace detail {
template <class From> struct like {
  template <class T> using cv = T;
  template <class T> using type = T;
};
template <class From> struct like<const From> {
  template <class T> using cv = const T;
  template <class T> using type = const T;
};
template <class From> struct like<volatile From> {
  template <class T> using cv = volatile T;
  template <class T> using type = volatile T;
};
template <class From> struct like<const volatile From> {
  template <class T> using cv = const volatile T;
  template <class T> using type = const volatile T;
};
template <class From> struct like<From &> {
  template <class T> using type = typename like<From>::template cv<T> &;
};
template <class From> struct like<From &&> {
  template <class T> using type = typename like<From>::template cv<T> &&;
};

template <class T, class U>
using both_lvalues = ternary<typename like<T>::template cv<U> &,
                             typename like<U>::template cv<T> &>;
template <class T, class U, class = void> struct reference_of {};
template <class T, class U>
struct reference_of<T &, U &, enable_if_t<is_reference_v<both_lvalues<T, U>>>> {
  using type = both_lvalues<T, U>;
};
template <class T, class U>
using both_rvalues =
    remove_reference_t<typename reference_of<T &, U &>::type> &&;
template <class T, class U>
struct reference_of<T &&, U &&,
                    enable_if_t<is_convertible_v<T &&, both_rvalues<T, U>> &&
                                is_convertible_v<U &&, both_rvalues<T, U>>>> {
  using type = both_rvalues<T, U>;
};
template <class T, class U>
struct reference_of<T &&, U &,
                    enable_if_t<is_convertible_v<
                        T &&, typename reference_of<const T &, U &>::type>>>
    : reference_of<const T &, U &> {};
template <class T, class U>
struct reference_of<T &, U &&, void_t<typename reference_of<U &&, T &>::type>>
    : reference_of<U &&, T &> {};

template <class T, class U>
using by_user =
    typename basic_common_reference<remove_cvref_t<T>, remove_cvref_t<U>,
                                    like<T>::template type,
                                    like<U>::template type>::type;

// The four ways to find a common reference, the best one first.
template <class T, class U, int Way, class = void>
struct common_reference_of : common_reference_of<T, U, Way + 1> {};
template <class T, class U> struct common_reference_of<T, U, 4, void> {};
template <class T, class U>
struct common_reference_of<
    T, U, 0,
    enable_if_t<
        is_reference_v<T> && is_reference_v<U> &&
        is_convertible_v<
            typename add_star<T>::type,
            typename add_star<typename reference_of<T, U>::type>::type> &&
        is_convertible_v<
            typename add_star<U>::type,
            typename add_star<typename reference_of<T, U>::type>::type>>>
    : reference_of<T, U> {};
template <class T, class U>
struct common_reference_of<T, U, 1, void_t<by_user<T, U>>> {
  using type = by_user<T, U>;
};
template <class T, class U>
struct common_reference_of<T, U, 2, void_t<ternary<T, U>>> {
  using type = ternary<T, U>;
};
template <class T, class U>
struct common_reference_of<T, U, 3, void_t<common_type_t<T, U>>>
    : common_type<T, U> {};

template <class, class...> struct common_reference_of_many {};
template <class T, class U, class... Rest>
struct common_reference_of_many<void_t<common_reference_t<T, U>>, T, U, Rest...>
    : common_reference<common_reference_t<T, U>, Rest...> {};
} // namespace detail

template <class T> struct common_reference<T> {
  using type = T;
};
template <class T, class U>
struct common_reference<T, U> : detail::common_reference_of<T, U, 0> {};
template <class T, class U, class V, class... Rest>
struct common_reference<T, U, V, Rest...>
    : detail::common_reference_of_many<void, T, U, V, Rest...> {};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

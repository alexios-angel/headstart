#ifndef HEADSTART_DETAIL_TUPLE_COMMON_HPP
#define HEADSTART_DETAIL_TUPLE_COMMON_HPP

#include "common_type.hpp"
#include "tuple.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What two tuples have in common: a tuple of what their parts have in common.
/// So a tuple of references can stand for a tuple of values, as an iterator
/// over several ranges needs it.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
template <class, class A, class B, template <class> class LikeA,
          template <class> class LikeB>
struct common_tuple {};
template <class... T, class... U, template <class> class LikeT,
          template <class> class LikeU>
struct common_tuple<void_t<tuple<common_reference_t<LikeT<T>, LikeU<U>>...>>,
                    tuple<T...>, tuple<U...>, LikeT, LikeU> {
  using type = tuple<common_reference_t<LikeT<T>, LikeU<U>>...>;
};

template <class, class A, class B> struct common_tuple_value {};
template <class... T, class... U>
struct common_tuple_value<void_t<tuple<common_type_t<T, U>...>>, tuple<T...>,
                          tuple<U...>> {
  using type = tuple<common_type_t<T, U>...>;
};
} // namespace detail

template <class... T, class... U, template <class> class LikeT,
          template <class> class LikeU>
struct basic_common_reference<tuple<T...>, tuple<U...>, LikeT, LikeU>
    : detail::common_tuple<void, tuple<T...>, tuple<U...>, LikeT, LikeU> {};
template <class... T, class... U>
struct common_type<tuple<T...>, tuple<U...>>
    : detail::common_tuple_value<void, tuple<T...>, tuple<U...>> {};

} // namespace HEADSTART_ABI
} // namespace headstart

#if HEADSTART_CONCEPTS
// The concepts of std ask std, so our iterators need an answer there, too.
HEADSTART_EXTENSIONS_ON
HEADSTART_BEGIN_STD
template <class, class, template <class> class, template <class> class>
struct basic_common_reference;
template <class... T, class... U, template <class> class LikeT,
          template <class> class LikeU>
struct basic_common_reference<headstart::tuple<T...>, headstart::tuple<U...>,
                              LikeT, LikeU>
    : headstart::basic_common_reference<headstart::tuple<T...>,
                                        headstart::tuple<U...>, LikeT, LikeU> {
};
HEADSTART_END_STD
HEADSTART_EXTENSIONS_OFF
#endif

#endif

#ifndef HEADSTART_DETAIL_USES_ALLOCATOR_HPP
#define HEADSTART_DETAIL_USES_ALLOCATOR_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Which types want an allocator when they are made, and how they take it.
namespace headstart {
inline namespace HEADSTART_ABI {

/// Says to a constructor that an allocator comes next.
struct allocator_arg_t {
  explicit allocator_arg_t() = default;
};
inline constexpr allocator_arg_t allocator_arg{};

namespace detail {
template <class T, class Alloc, class = void>
inline constexpr bool names_allocator = false;
template <class T, class Alloc>
inline constexpr bool
    names_allocator<T, Alloc, void_t<typename T::allocator_type>> =
        is_convertible_v<Alloc, typename T::allocator_type>;
} // namespace detail

/// Whether a T takes an allocator of this type when it is made. Specialise it
/// for types that have no member allocator_type.
template <class T, class Alloc>
struct uses_allocator : bool_constant<detail::names_allocator<T, Alloc>> {};
template <class T, class Alloc>
inline constexpr bool uses_allocator_v = uses_allocator<T, Alloc>::value;

namespace detail {
/// Where a T takes the allocator: nowhere (0), before the other arguments (1)
/// or behind them (2).
template <class T, class Alloc, class... Args>
using allocator_place = integral_constant<
    int, !uses_allocator_v<remove_cv_t<T>, Alloc>                         ? 0
         : is_constructible_v<T, allocator_arg_t, const Alloc &, Args...> ? 1
                                                                          : 2>;
} // namespace detail

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

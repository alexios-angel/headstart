#ifndef HEADSTART_NEW_HPP
#define HEADSTART_NEW_HPP

#include "detail/core.hpp"
#include <new>

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Memory from the system, as in <new>. The compiler itself knows these names,
/// so they are the ones of std.

namespace headstart {
inline namespace HEADSTART_ABI {

using std::align_val_t;
using std::bad_alloc;
using std::bad_array_new_length;
using std::nothrow;
using std::nothrow_t;
#if defined(__cpp_impl_destroying_delete) && HEADSTART_STANDARD > 201703L
using std::destroying_delete;
using std::destroying_delete_t;
#endif
using std::get_new_handler;
using std::new_handler;
using std::set_new_handler;

/// How far two objects have to be apart so that threads don't slow each other
/// down, and how close for one read to fetch both.
#if defined(__aarch64__) && defined(__APPLE__)
inline constexpr size_t hardware_destructive_interference_size = 128;
#else
inline constexpr size_t hardware_destructive_interference_size = 64;
#endif
inline constexpr size_t hardware_constructive_interference_size = 64;

/// Makes the compiler forget what it knows about the object at this place.
template <class T> [[nodiscard]] constexpr T *launder(T *place) noexcept {
  static_assert(!is_same_v<remove_cv_t<T>, void>,
                "headstart::launder needs the type of the object");
  return __builtin_launder(place);
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

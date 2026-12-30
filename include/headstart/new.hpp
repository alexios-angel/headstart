#ifndef HEADSTART_NEW_HPP
#define HEADSTART_NEW_HPP

#include "detail/core.hpp"
#if __has_include(<new>)
#include <new>
#else
namespace std {
enum class align_val_t : decltype(sizeof(0)) {};
struct nothrow_t {
  explicit nothrow_t() = default;
};
inline constexpr nothrow_t nothrow{};
#if defined(__cpp_impl_destroying_delete)
struct destroying_delete_t {
  explicit destroying_delete_t() = default;
};
inline constexpr destroying_delete_t destroying_delete{};
#endif
} // namespace std
void *operator new(decltype(sizeof(0)), const std::nothrow_t &) noexcept;
void *operator new[](decltype(sizeof(0)), const std::nothrow_t &) noexcept;
#endif

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Memory from the system, as in <new>. The compiler itself knows these names,
/// so they are the ones of std. A program without any C++ library has those
/// that need no function of such a library.

namespace headstart {
inline namespace HEADSTART_ABI {

using std::align_val_t;
using std::nothrow;
using std::nothrow_t;
#if defined(__cpp_impl_destroying_delete) && HEADSTART_STANDARD > 201703L
using std::destroying_delete;
using std::destroying_delete_t;
#endif
#if __has_include(<new>)
using std::bad_alloc;
using std::bad_array_new_length;
using std::get_new_handler;
using std::new_handler;
using std::set_new_handler;
#endif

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

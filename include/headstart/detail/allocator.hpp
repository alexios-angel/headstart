#ifndef HEADSTART_DETAIL_ALLOCATOR_HPP
#define HEADSTART_DETAIL_ALLOCATOR_HPP

#include "array_types.hpp"
#include "construct.hpp"
#include "raise.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Memory for objects that are made later, also in a constant.
///
/// In a constant only two things give memory: `new T[n]`, for which a T has to
/// be made of nothing, and std::allocator. Its header takes longer to read than
/// all of Headstart, so it is only named here. A program that needs it, for a
/// constant vector of a type without a default constructor, includes <memory>
/// before it uses that vector.

HEADSTART_BEGIN_STD
template <class T> class allocator;
HEADSTART_END_STD
namespace std {
enum class align_val_t : decltype(sizeof(0));
} // namespace std

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

#if HEADSTART_HAS_BUILTIN(__builtin_operator_new)
// With these the compiler may leave out memory that nobody needs.
#define HEADSTART_OPERATOR(name) __builtin_operator_##name
#else
#define HEADSTART_OPERATOR(name) ::operator name
#endif

#if HEADSTART_EXCEPTIONS && !HEADSTART_MSVC
// Every `new T[n]` of the compiler calls it when n is too large.
// NOLINTNEXTLINE(bugprone-reserved-identifier,readability-identifier-naming)
extern "C" void __cxa_throw_bad_array_new_length()
    __attribute__((__noreturn__));
#endif
[[noreturn]] HEADSTART_COLD inline void too_many_objects() {
#if HEADSTART_EXCEPTIONS && !HEADSTART_MSVC
  detail::__cxa_throw_bad_array_new_length();
#else
  HEADSTART_ABORT("more objects than memory can hold");
#endif
}

template <class T>
inline constexpr bool needs_alignment =
    alignof(T) > __STDCPP_DEFAULT_NEW_ALIGNMENT__;

#if HEADSTART_CONSTANT_MEMORY
/// Whether a constant can make a T of nothing. That takes a literal type.
/// Visual Studio may end with an error of its own (C1001) at the T() of another
/// one, so it doesn't get to see that.
template <class T, bool = __is_literal_type(T), class = void>
inline constexpr bool begins_in_constants = false;
template <class T>
inline constexpr bool begins_in_constants<
    T, true, void_t<bool_constant<(static_cast<void>(T()), true)>>> = true;
template <class T, size_t N>
inline constexpr bool begins_in_constants<T[N], true, void> =
    begins_in_constants<T>;

/// Whether the program has read <memory>. The first answer for a T stays.
template <class T, class = void>
inline constexpr bool has_std_allocator = false;
template <class T>
inline constexpr bool
    has_std_allocator<T, void_t<decltype(sizeof(std::allocator<T>))>> = true;
[[noreturn]] inline void std_memory_is_missing() noexcept {
  detail::fail("a constant that makes such objects has to include <memory>");
}

/// Gives as many objects made of nothing. T may be an array.
template <class T> constexpr T *new_row(size_t count) {
  if constexpr (!is_array_v<T>) {
    // new T[1] puts a count in front of a T that has a destructor. GCC 11 can't
    // compare an address behind that count with the one of another object.
    if (count == 1) {
      return new T;
    }
  }
  return new T[count];
}
template <class T> constexpr void delete_row(T *place, size_t count) {
  if constexpr (!is_array_v<T>) {
    if (count == 1) {
      delete place;
      return;
    }
  }
  delete[] place;
}
/// Makes an object of nothing, or each one of an array.
template <class T> constexpr void make_parts(T &object) {
  detail::make(__builtin_addressof(object));
}
template <class T, size_t N> constexpr void make_parts(T (&objects)[N]) {
  for (T &object : objects) {
    detail::make_parts(object);
  }
}
template <class T> constexpr T *allocate_in_constant(size_t count) {
  if constexpr (begins_in_constants<T>) {
    T *place = detail::new_row<T>(count);
    // What the caller gets is memory, not objects.
    for (size_t i = ends_as_bytes<T> ? count : 0; i < count; ++i) {
      detail::unmake(place[i]);
    }
    return place;
  } else if constexpr (has_std_allocator<T>) {
    return std::allocator<T>{}.allocate(count);
  } else {
    detail::std_memory_is_missing();
  }
}
template <class T> constexpr void free_in_constant(T *place, size_t count) {
  if constexpr (begins_in_constants<T>) {
    // delete[] ends each of them, so they have to be there.
    for (size_t i = ends_as_bytes<T> ? count : 0; i < count; ++i) {
      detail::make_parts(place[i]);
    }
    detail::delete_row(place, count);
  } else if constexpr (has_std_allocator<T>) {
    std::allocator<T>{}.deallocate(place, count);
  } else {
    detail::std_memory_is_missing();
  }
}
#endif
/// Follows when an allocator has ended an object in a way of its own. In a
/// constant, memory for numbers is a row of numbers, and delete[] would miss
/// one that has ended.
template <class T> constexpr void leave_memory([[maybe_unused]] T *place) {
#if HEADSTART_CONSTANT_MEMORY
  if constexpr (ends_as_bytes<T> && begins_in_constants<T>) {
    if (__builtin_is_constant_evaluated()) {
      detail::make_parts(*place);
    }
  }
#endif
}

/// Memory for this many objects.
template <class T>
[[nodiscard]] HEADSTART_CONSTEXPR20 T *allocate(size_t count) {
  if (count > static_cast<size_t>(-1) / sizeof(T)) {
    detail::too_many_objects();
  }
#if HEADSTART_CONSTANT_MEMORY
  if (__builtin_is_constant_evaluated()) {
    return detail::allocate_in_constant<T>(count);
  }
#endif
  if constexpr (needs_alignment<T>) {
    return static_cast<T *>(HEADSTART_OPERATOR(new)(
        count * sizeof(T), static_cast<std::align_val_t>(alignof(T))));
  } else {
    return static_cast<T *>(HEADSTART_OPERATOR(new)(count * sizeof(T)));
  }
}

/// Gives the memory back. The count is the one with which it was allocated.
template <class T>
HEADSTART_CONSTEXPR20 void free(T *place,
                                [[maybe_unused]] size_t count) noexcept {
#if HEADSTART_CONSTANT_MEMORY
  if (__builtin_is_constant_evaluated()) {
    detail::free_in_constant(place, count);
    return;
  }
#endif
#ifdef __cpp_sized_deallocation
  if constexpr (needs_alignment<T>) {
    HEADSTART_OPERATOR(delete)(place, count * sizeof(T),
                               static_cast<std::align_val_t>(alignof(T)));
  } else {
    HEADSTART_OPERATOR(delete)(place, count * sizeof(T));
  }
#else
  if constexpr (needs_alignment<T>) {
    HEADSTART_OPERATOR(delete)(place,
                               static_cast<std::align_val_t>(alignof(T)));
  } else {
    HEADSTART_OPERATOR(delete)(place);
  }
#endif
}
#undef HEADSTART_OPERATOR

} // namespace detail

/// What allocate_at_least gives: memory, and for how many objects it is.
template <class Pointer, class Size = size_t> struct allocation_result {
  Pointer ptr;
  Size count;
};

/// Gets memory from operator new. This is the allocator of every container that
/// isn't told to use another one.
template <class T> class allocator {
  static_assert(!is_const_v<T>, "a constant object needs no allocator");

public:
  using value_type = T;
  using size_type = size_t;
  using difference_type = ptrdiff_t;
  using propagate_on_container_move_assignment = true_type;
  using is_always_equal = true_type;

  constexpr allocator() noexcept = default;
  template <class U> constexpr allocator(const allocator<U> &) noexcept {}

  [[nodiscard]] HEADSTART_CONSTEXPR20 T *allocate(size_t count) {
    return detail::allocate<T>(count);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 allocation_result<T *>
  allocate_at_least(size_t count) {
    return {allocate(count), count};
  }
  HEADSTART_CONSTEXPR20 void deallocate(T *place, size_t count) noexcept {
    detail::free(place, count);
  }
};
template <> class allocator<void> {
public:
  using value_type = void;
  using size_type = size_t;
  using difference_type = ptrdiff_t;
  using propagate_on_container_move_assignment = true_type;
  using is_always_equal = true_type;
  constexpr allocator() noexcept = default;
  template <class U> constexpr allocator(const allocator<U> &) noexcept {}
};
template <class T, class U>
[[nodiscard]] constexpr bool
operator==(const allocator<T> & /*unused*/,
           const allocator<U> & /*unused*/) noexcept {
  return true;
}
#if !HEADSTART_SPACESHIP
template <class T, class U>
[[nodiscard]] constexpr bool
operator!=(const allocator<T> & /*unused*/,
           const allocator<U> & /*unused*/) noexcept {
  return false;
}
#endif

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

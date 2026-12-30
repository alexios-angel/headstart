#ifndef HEADSTART_DETAIL_POINTER_TRAITS_HPP
#define HEADSTART_DETAIL_POINTER_TRAITS_HPP

#include "decay.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What belongs to a pointer, or to a class that behaves like one.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

template <class Pointer> struct first_argument {};
template <template <class, class...> class Pointer, class T, class... Rest>
struct first_argument<Pointer<T, Rest...>> {
  using type = T;
};
template <class Pointer, class = void>
struct element_member : first_argument<Pointer> {};
template <class Pointer>
struct element_member<Pointer, void_t<typename Pointer::element_type>> {
  using type = typename Pointer::element_type;
};

template <class Pointer, class U> struct replace_argument {};
template <template <class, class...> class Pointer, class T, class... Rest,
          class U>
struct replace_argument<Pointer<T, Rest...>, U> {
  using type = Pointer<U, Rest...>;
};
template <class Pointer, class U, class = void>
struct rebound : replace_argument<Pointer, U> {};
template <class Pointer, class U>
struct rebound<Pointer, U, void_t<typename Pointer::template rebind<U>>> {
  using type = typename Pointer::template rebind<U>;
};

template <class T, class = void> struct difference_member_or {
  using type = ptrdiff_t;
};
template <class T>
struct difference_member_or<T, void_t<typename T::difference_type>> {
  using type = typename T::difference_type;
};

/// Nothing, if it can't be said what the pointer points to.
template <class Pointer, class = void> struct traits_of_fancy_pointer {};
template <class Pointer>
struct traits_of_fancy_pointer<Pointer,
                               void_t<typename element_member<Pointer>::type>> {
  using pointer = Pointer;
  using element_type = typename element_member<Pointer>::type;
  using difference_type = typename difference_member_or<Pointer>::type;
  template <class U> using rebind = typename rebound<Pointer, U>::type;

private:
  struct nothing {};

public:
  [[nodiscard]] static constexpr pointer
  pointer_to(conditional_t<is_same_v<remove_cv_t<element_type>, void>, nothing,
                           element_type> &object) {
    return Pointer::pointer_to(object);
  }
};
} // namespace detail

/// The types that belong to a pointer, and how to make one of an object.
template <class Pointer>
struct pointer_traits : detail::traits_of_fancy_pointer<Pointer> {};
template <class T> struct pointer_traits<T *> {
  using pointer = T *;
  using element_type = T;
  using difference_type = ptrdiff_t;
  template <class U> using rebind = U *;

private:
  struct nothing {};

public:
  [[nodiscard]] static constexpr pointer
  pointer_to(conditional_t<is_same_v<remove_cv_t<T>, void>, nothing, T>
                 &object) noexcept {
    return __builtin_addressof(object);
  }
};

namespace detail {
template <class Pointer, class = void>
inline constexpr bool traits_know_address = false;
template <class Pointer>
inline constexpr bool traits_know_address<
    Pointer, void_t<decltype(pointer_traits<Pointer>::to_address(
                 declval<const Pointer &>()))>> = true;
template <class Pointer, class = void>
inline constexpr bool arrow_known = false;
template <class Pointer>
inline constexpr bool arrow_known<
    Pointer, void_t<decltype(declval<const Pointer &>().operator->())>> = true;
} // namespace detail

/// The plain pointer behind one that is a class. It needn't point to an object.
template <class T, class... Never>
[[nodiscard]] constexpr T *to_address(T *pointer,
                                      detail::never<Never>...) noexcept {
  static_assert(is_const_v<const T>, "a function has no address of this kind");
  return pointer;
}
template <class Pointer,
          enable_if_t<detail::traits_know_address<Pointer> ||
                          detail::arrow_known<Pointer>,
                      int> = 0,
          class... Never>
[[nodiscard]] constexpr auto to_address(const Pointer &pointer,
                                        detail::never<Never>...) noexcept {
  if constexpr (detail::traits_know_address<Pointer>) {
    return pointer_traits<Pointer>::to_address(pointer);
  } else {
    return headstart::to_address(pointer.operator->());
  }
}

/// Says to the compiler that a pointer is a multiple of N. Nobody checks it.
template <size_t N, class T>
[[nodiscard]] constexpr T *assume_aligned(T *pointer) {
  static_assert(N != 0 && (N & (N - 1)) == 0, "N has to be a power of two");
  if (__builtin_is_constant_evaluated()) {
    return pointer;
  }
#if HEADSTART_MSVC
  __assume(reinterpret_cast<size_t>(pointer) % N == 0);
  return pointer;
#else
  return static_cast<T *>(__builtin_assume_aligned(pointer, N));
#endif
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

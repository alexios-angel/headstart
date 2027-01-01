#ifndef HEADSTART_DETAIL_OUT_PTR_HPP
#define HEADSTART_DETAIL_OUT_PTR_HPP

#include "pointer_traits.hpp"
#include "tuple.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Smart pointers for functions that put a pointer into one of their arguments,
/// as many of C do.

namespace headstart {
inline namespace HEADSTART_ABI {

template <class T> class shared_ptr;

namespace detail {
/// The plain pointer that belongs to a smart one: its member type `pointer`,
/// or else a pointer to its elements, or else another type.
template <class Smart, class Other>
type_identity<typename Smart::pointer> find_pointer(int, int);
template <class Smart, class Other>
type_identity<typename pointer_traits<Smart>::element_type *> find_pointer(int,
                                                                           ...);
template <class Smart, class Other> type_identity<Other> find_pointer(...);
template <class Smart, class Other = void>
using inner_pointer = typename decltype(find_pointer<Smart, Other>(0, 0))::type;

template <class Always, class Smart, class... Args>
inline constexpr bool resets_with = false;
template <class Smart, class... Args>
inline constexpr bool
    resets_with<void_t<decltype(declval<Smart &>().reset(declval<Args>()...))>,
                Smart, Args...> = true;

template <class Smart> inline constexpr bool is_shared_ptr = false;
template <class T> inline constexpr bool is_shared_ptr<shared_ptr<T>> = true;

/// Gives a smart pointer what a function has put into a plain one.
template <class Smart, class Pointer, class... Args>
constexpr void hand_over(Smart &smart, Pointer pointer, tuple<Args...> &rest) {
  using given = inner_pointer<Smart, Pointer>;
  headstart::apply(
      [&](auto &&...args) {
        if constexpr (resets_with<void, Smart, given, Args...>) {
          smart.reset(static_cast<given>(pointer),
                      static_cast<Args &&>(args)...);
        } else {
          static_assert(is_constructible_v<Smart, given, Args...>,
                        "this pointer can't be made of a plain one");
          smart =
              Smart(static_cast<given>(pointer), static_cast<Args &&>(args)...);
        }
      },
      static_cast<tuple<Args...> &&>(rest));
}

/// Looks like the address of a plain pointer.
template <class Pointer> class pointer_address {
public:
  explicit constexpr pointer_address(Pointer first) noexcept : pointer(first) {}
  pointer_address(const pointer_address &) = delete;
  pointer_address &operator=(const pointer_address &) = delete;

  [[nodiscard]] constexpr operator Pointer *() const noexcept {
    return const_cast<Pointer *>(__builtin_addressof(pointer));
  }
  /// Functions for many types take a void **.
  template <class P = Pointer, enable_if_t<!is_same_v<P, void *>, int> = 0>
  [[nodiscard]] operator void **() const noexcept {
    static_assert(is_plain_pointer<P>,
                  "only a plain pointer looks like a void *");
    return reinterpret_cast<void **>(
        const_cast<Pointer *>(__builtin_addressof(pointer)));
  }

protected:
  Pointer pointer;
};
} // namespace detail

/// Stands for the address of a plain pointer as long as a function is called,
/// and gives that pointer to a smart one afterwards. What the smart one had
/// before is gone at once.
template <class Smart, class Pointer, class... Args>
class [[nodiscard]] out_ptr_t : public detail::pointer_address<Pointer> {
  static_assert(!detail::is_shared_ptr<Smart> || sizeof...(Args) != 0,
                "a shared_ptr needs a deleter, or it would forget its own");

public:
  explicit constexpr out_ptr_t(Smart &smart, Args... args)
      : detail::pointer_address<Pointer>(Pointer()), smart_(smart),
        rest_(static_cast<Args &&>(args)...) {
    if constexpr (detail::resets_with<void, Smart>) {
      smart.reset();
    } else {
      smart = Smart();
    }
  }
  HEADSTART_CONSTEXPR20 ~out_ptr_t() {
    if (this->pointer) {
      detail::hand_over(smart_, this->pointer, rest_);
    }
  }

private:
  Smart &smart_;
  tuple<Args...> rest_;
};

/// The same for a function that also reads the pointer, and frees the old
/// object if it puts another one there.
template <class Smart, class Pointer, class... Args>
class [[nodiscard]] inout_ptr_t : public detail::pointer_address<Pointer> {
  static_assert(!detail::is_shared_ptr<Smart>,
                "a shared_ptr can't give its object away");

public:
  explicit constexpr inout_ptr_t(Smart &smart, Args... args)
      : detail::pointer_address<Pointer>(plain(smart)), smart_(smart),
        rest_(static_cast<Args &&>(args)...) {
    if constexpr (!detail::is_plain_pointer<Smart>) {
      // Now the function has it.
      static_cast<void>(smart.release());
    }
  }
  HEADSTART_CONSTEXPR20 ~inout_ptr_t() {
    bool is_given = detail::is_plain_pointer<Smart> || this->pointer;
    if (is_given) {
      detail::hand_over(smart_, this->pointer, rest_);
    }
  }

private:
  static constexpr Pointer plain(Smart &smart) noexcept {
    if constexpr (detail::is_plain_pointer<Smart>) {
      return static_cast<Pointer>(smart);
    } else {
      return static_cast<Pointer>(smart.get());
    }
  }

  Smart &smart_;
  tuple<Args...> rest_;
};

/// For a call such as `open_file(hs::out_ptr(file), "name")`, where `file` is a
/// unique_ptr and the function wants the address of a plain pointer.
template <class Pointer = void, class Smart, class... Args>
constexpr auto out_ptr(Smart &smart, Args &&...args) {
  using plain = conditional_t<is_same_v<Pointer, void>,
                              detail::inner_pointer<Smart>, Pointer>;
  return out_ptr_t<Smart, plain, Args &&...>(smart,
                                             static_cast<Args &&>(args)...);
}
template <class Pointer = void, class Smart, class... Args>
constexpr auto inout_ptr(Smart &smart, Args &&...args) {
  using plain = conditional_t<is_same_v<Pointer, void>,
                              detail::inner_pointer<Smart>, Pointer>;
  return inout_ptr_t<Smart, plain, Args &&...>(smart,
                                               static_cast<Args &&>(args)...);
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

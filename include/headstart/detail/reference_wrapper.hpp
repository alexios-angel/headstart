#ifndef HEADSTART_DETAIL_REFERENCE_WRAPPER_HPP
#define HEADSTART_DETAIL_REFERENCE_WRAPPER_HPP

#include "decay.hpp"
#include "invoke.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
template <class T> constexpr T &take_reference(T &value) noexcept {
  return value;
}
template <class T> void take_reference(T &&) = delete;
template <class T, class From, class = void>
inline constexpr bool refers_to = false;
template <class T, class From>
inline constexpr bool refers_to<
    T, From, void_t<decltype(detail::take_reference<T>(declval<From>()))>> =
    true;
} // namespace detail

/// A reference that can be copied and assigned like a value.
template <class T> class reference_wrapper {
public:
  using type = T;

  template <
      class From,
      enable_if_t<!is_same_v<remove_cvref_t<From>, reference_wrapper>, int> = 0,
      enable_if_t<detail::refers_to<T, From>, int> = 0>
  constexpr reference_wrapper(From &&from) noexcept(
      noexcept(detail::take_reference<T>(declval<From>())))
      // The address of a cast is no constant in Visual Studio.
      : place_(__builtin_addressof(
            detail::take_reference<T>(static_cast<From &&>(from)))) {}

  constexpr operator T &() const noexcept { return *place_; }
  [[nodiscard]] constexpr T &get() const noexcept { return *place_; }

  /// Calls what it refers to.
  template <class... Args>
  constexpr invoke_result_t<T &, Args...> operator()(Args &&...args) const
      noexcept(is_nothrow_invocable_v<T &, Args...>) {
    return detail::invoke(*place_, static_cast<Args &&>(args)...);
  }

private:
  T *place_;
};
template <class T> reference_wrapper(T &) -> reference_wrapper<T>;

#if HEADSTART_CONCEPTS
template <class T>
  requires requires(const T &a) { static_cast<bool>(a == a); }
[[nodiscard]] constexpr bool operator==(reference_wrapper<T> a,
                                        reference_wrapper<T> b) {
  return a.get() == b.get();
}
template <class T>
  requires requires(const T &a) { static_cast<bool>(a == a); }
[[nodiscard]] constexpr bool operator==(reference_wrapper<T> a, const T &b) {
  return a.get() == b;
}
template <class T>
  requires(!is_const_v<T>) &&
          requires(const T &a) { static_cast<bool>(a == a); }
[[nodiscard]] constexpr bool operator==(reference_wrapper<T> a,
                                        reference_wrapper<const T> b) {
  return a.get() == b.get();
}
#endif

/// A reference_wrapper for a variable, so that a function that copies its
/// arguments gets a reference.
template <class T, class... Never>
[[nodiscard]] constexpr reference_wrapper<T>
ref(T &value, detail::never<Never>...) noexcept {
  return reference_wrapper<T>(value);
}
template <class T>
[[nodiscard]] constexpr reference_wrapper<T>
ref(reference_wrapper<T> value) noexcept {
  return value;
}
template <class T, class... Never>
void ref(const T &&, detail::never<Never>...) = delete;
/// The same, only to be read.
template <class T, class... Never>
[[nodiscard]] constexpr reference_wrapper<const T>
cref(const T &value, detail::never<Never>...) noexcept {
  return reference_wrapper<const T>(value);
}
template <class T>
[[nodiscard]] constexpr reference_wrapper<const T>
cref(reference_wrapper<T> value) noexcept {
  return value;
}
template <class T, class... Never>
void cref(const T &&, detail::never<Never>...) = delete;

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

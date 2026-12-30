#ifndef HEADSTART_ANY_HPP
#define HEADSTART_ANY_HPP

#include "detail/decay.hpp"
#include "detail/kept.hpp"
#include "detail/raise.hpp"
#include "detail/sequence.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// A value of any type that can be copied.

namespace headstart {
inline namespace HEADSTART_ABI {

/// What any_cast<T>(a) throws when `a` has no T.
class bad_any_cast : public exception {
public:
  constexpr bad_any_cast() noexcept = default;
  constexpr bad_any_cast(const bad_any_cast &) noexcept = default;
  bad_any_cast &operator=(const bad_any_cast &) noexcept = default;
  // GCC before version 13 finds it in a constant only if it has a body.
  // NOLINTNEXTLINE(modernize-use-equals-default)
  HEADSTART_CONSTEXPR20 ~bad_any_cast() override {}
  [[nodiscard]] HEADSTART_CONSTEXPR20 const char *
  what() const noexcept override {
    return "headstart::bad_any_cast";
  }
};

class any;
/// A pointer to the T that `from` has, or nullptr if it has something else.
template <class T>
[[nodiscard]] constexpr const T *any_cast(const any *from) noexcept;

/// A value of any type, or nothing. Who wants it back has to know its type.
class any {
  template <class T> using kept = detail::kept<T, false>;
  /// Whether an any can keep a T.
  template <class T>
  static constexpr bool can_keep = is_constructible_v<T, const T &>;

public:
  constexpr any() noexcept = default;
  HEADSTART_CONSTEXPR20 any(const any &other) : facts_(other.facts_) {
    if (is_only_bytes()) {
      space_ = other.space_;
    } else {
      facts_->copy(space_, other.space_);
    }
  }
  constexpr any(any &&other) noexcept
      : space_(other.space_), facts_(other.facts_) {
    other.facts_ = nullptr;
  }
  template <class From, class T = decay_t<From>,
            enable_if_t<!is_same_v<T, any> && !detail::is_in_place<T>, int> = 0,
            enable_if_t<can_keep<T>, int> = 0>
  HEADSTART_CONSTEXPR20 any(From &&from) : facts_(&kept<T>::facts) {
    kept<T>::make(space_, static_cast<From &&>(from));
  }
  template <class From, class... Args, class T = decay_t<From>,
            enable_if_t<can_keep<T> && is_constructible_v<T, Args...>, int> = 0>
  HEADSTART_CONSTEXPR20 explicit any(in_place_type_t<From>, Args &&...args)
      : facts_(&kept<T>::facts) {
    kept<T>::make(space_, static_cast<Args &&>(args)...);
  }
  template <class From, class U, class... Args, class T = decay_t<From>,
            enable_if_t<
                can_keep<T> &&
                    is_constructible_v<T, std::initializer_list<U> &, Args...>,
                int> = 0>
  HEADSTART_CONSTEXPR20 explicit any(in_place_type_t<From>,
                                     std::initializer_list<U> list,
                                     Args &&...args)
      : facts_(&kept<T>::facts) {
    kept<T>::make(space_, list, static_cast<Args &&>(args)...);
  }
  HEADSTART_CONSTEXPR20 ~any() { reset(); }

  // NOLINTNEXTLINE(bugprone-unhandled-self-assignment): the copy comes first.
  HEADSTART_CONSTEXPR20 any &operator=(const any &other) {
    any(other).swap(*this);
    return *this;
  }
  HEADSTART_CONSTEXPR20 any &operator=(any &&other) noexcept {
    if (this != &other) {
      reset();
      swap(other);
    }
    return *this;
  }
  template <class From, class T = decay_t<From>,
            enable_if_t<!is_same_v<T, any>, int> = 0,
            enable_if_t<can_keep<T>, int> = 0>
  HEADSTART_CONSTEXPR20 any &operator=(From &&from) {
    any(static_cast<From &&>(from)).swap(*this);
    return *this;
  }

  /// Ends the old value and makes a new one of these arguments.
  template <class From, class... Args, class T = decay_t<From>,
            enable_if_t<can_keep<T> && is_constructible_v<T, Args...>, int> = 0>
  HEADSTART_CONSTEXPR20 T &emplace(Args &&...args) {
    reset();
    kept<T>::make(space_, static_cast<Args &&>(args)...);
    facts_ = &kept<T>::facts;
    return kept<T>::at(space_);
  }
  template <class From, class U, class... Args, class T = decay_t<From>,
            enable_if_t<
                can_keep<T> &&
                    is_constructible_v<T, std::initializer_list<U> &, Args...>,
                int> = 0>
  HEADSTART_CONSTEXPR20 T &emplace(std::initializer_list<U> list,
                                   Args &&...args) {
    reset();
    kept<T>::make(space_, list, static_cast<Args &&>(args)...);
    facts_ = &kept<T>::facts;
    return kept<T>::at(space_);
  }
  constexpr void reset() noexcept {
    if (!is_only_bytes()) {
      facts_->destroy(space_);
    }
    facts_ = nullptr;
  }
  constexpr void swap(any &other) noexcept {
    const detail::kept_space space = space_;
    const detail::kept_facts *facts = facts_;
    space_ = other.space_;
    facts_ = other.facts_;
    other.space_ = space;
    other.facts_ = facts;
  }

  [[nodiscard]] constexpr bool has_value() const noexcept {
    return facts_ != nullptr;
  }
#ifdef __cpp_rtti
  /// The type of the value, or that of void.
  [[nodiscard]] constexpr const std::type_info &type() const noexcept {
    return facts_ != nullptr ? *facts_->type : typeid(void);
  }
#endif

private:
  template <class T>
  friend constexpr const T *any_cast(const any *from) noexcept;

  [[nodiscard]] constexpr bool is_only_bytes() const noexcept {
    return facts_ == nullptr || facts_->is_only_bytes();
  }
  template <class T> [[nodiscard]] constexpr bool has() const noexcept {
#ifdef __cpp_rtti
    // Another library of the same program may have facts of its own about T.
    if (!__builtin_is_constant_evaluated()) {
      return facts_ == &kept<remove_cv_t<T>>::facts ||
             (facts_ != nullptr && *facts_->type == typeid(T));
    }
#endif
    return facts_ == &kept<remove_cv_t<T>>::facts;
  }

  detail::kept_space space_{};
  const detail::kept_facts *facts_ = nullptr;
};

constexpr void swap(any &a, any &b) noexcept { a.swap(b); }

template <class T> constexpr const T *any_cast(const any *from) noexcept {
  static_assert(!is_same_v<remove_cv_t<T>, void>, "an any never has a void");
  if constexpr (is_same_v<decay_t<T>, remove_cv_t<T>> &&
                is_constructible_v<T, const T &>) {
    if (from != nullptr && from->has<T>()) {
      return __builtin_addressof(any::kept<remove_cv_t<T>>::at(from->space_));
    }
  }
  return nullptr;
}
template <class T> [[nodiscard]] constexpr T *any_cast(any *from) noexcept {
  return const_cast<T *>(
      headstart::any_cast<T>(static_cast<const any *>(from)));
}

namespace detail {
template <class T, class From, class Any> constexpr T cast_any(Any &a) {
  static_assert(__is_constructible(T, From), "a T can't be made of this any");
  auto *value = headstart::any_cast<remove_cvref_t<T>>(&a);
  if (value == nullptr) {
    detail::raise<bad_any_cast>();
  }
  return static_cast<T>(static_cast<From>(*value));
}
} // namespace detail

/// The value as a T, which has to be its type. T can be a reference to it.
template <class T> [[nodiscard]] constexpr T any_cast(const any &a) {
  return detail::cast_any<T, const remove_cvref_t<T> &>(a);
}
template <class T> [[nodiscard]] constexpr T any_cast(any &a) {
  return detail::cast_any<T, remove_cvref_t<T> &>(a);
}
template <class T> [[nodiscard]] constexpr T any_cast(any &&a) {
  return detail::cast_any<T, remove_cvref_t<T>>(a);
}

/// An any with a T that is made of these arguments.
template <
    class T, class... Args,
    enable_if_t<is_constructible_v<any, in_place_type_t<T>, Args...>, int> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 any make_any(Args &&...args) {
  return any(in_place_type<T>, static_cast<Args &&>(args)...);
}
template <class T, class U, class... Args,
          enable_if_t<is_constructible_v<any, in_place_type_t<T>,
                                         std::initializer_list<U> &, Args...>,
                      int> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 any make_any(std::initializer_list<U> list,
                                                 Args &&...args) {
  return any(in_place_type<T>, list, static_cast<Args &&>(args)...);
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif

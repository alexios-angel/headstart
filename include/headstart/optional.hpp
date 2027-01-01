#ifndef HEADSTART_OPTIONAL_HPP
#define HEADSTART_OPTIONAL_HPP

#include "detail/hash.hpp"
#include "detail/optional.hpp"
#include "detail/relations.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// A value that may be missing.

HEADSTART_EXTENSIONS_ON

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
/// Whether a T & is made of a From and still refers to something afterwards.
template <class T, class From>
inline constexpr bool refers =
#if HEADSTART_HAS_BUILTIN(__reference_constructs_from_temporary)
    is_constructible_v<T &, From> &&
    !__reference_constructs_from_temporary(T &, From);
#else
    // Only a const reference takes a temporary, and a class may convert itself.
    is_constructible_v<T &, From> &&
    (!is_const_v<T> || __is_class(remove_cvref_t<From>) ||
     (is_lvalue_reference_v<From> &&
      is_convertible_v<remove_reference_t<From> *, T *>));
#endif
/// The same for the value of another optional.
template <class T, class U, class From>
inline constexpr bool refers_to_other =
    !is_same_v<U, T &> && !is_same_v<remove_cv_t<T>, optional<U>> &&
    refers<T, From>;
} // namespace detail

/// A reference or nothing. Assigning makes it refer to something else.
template <class T> class optional<T &> {
public:
  using value_type = T;
  using iterator = T *;

  constexpr optional() noexcept = default;
  constexpr optional(nullopt_t) noexcept {}
  template <class U, enable_if_t<detail::refers<T, U>, int> = 0>
  constexpr explicit optional(in_place_t, U &&from) noexcept(
      is_nothrow_constructible_v<T &, U>)
      : place_(address(static_cast<U &&>(from))) {}
  template <class U, enable_if_t<detail::may_be_value<optional, U>, int> = 0,
            enable_if_t<detail::refers<T, U>, int> = 0>
  constexpr explicit(!is_convertible_v<U, T &>)
      optional(U &&from) noexcept(is_nothrow_constructible_v<T &, U>)
      : place_(address(static_cast<U &&>(from))) {}
// NOLINTBEGIN(bugprone-macro-parentheses)
#define HEADSTART_OPTIONAL_REFERENCE(given, passed)                            \
  template <class U,                                                           \
            enable_if_t<detail::refers_to_other<T, U, passed>, int> = 0>       \
  constexpr explicit(!is_convertible_v<passed, T &>)                           \
      optional(given other) noexcept(is_nothrow_constructible_v<T &, passed>)  \
      : place_(other.has_value() ? address(static_cast<passed>(*other))        \
                                 : nullptr) {}
  HEADSTART_OPTIONAL_REFERENCE(optional<U> &, U &)
  HEADSTART_OPTIONAL_REFERENCE(const optional<U> &, const U &)
  HEADSTART_OPTIONAL_REFERENCE(optional<U> &&, U &&)
  HEADSTART_OPTIONAL_REFERENCE(const optional<U> &&, const U &&)
  // NOLINTEND(bugprone-macro-parentheses)
  template <class Tag, class F, class... Args,
            enable_if_t<is_same_v<Tag, detail::from_call>, int> = 0>
  constexpr optional(Tag, F &&f, Args &&...args)
      : place_(address(detail::invoke(static_cast<F &&>(f),
                                      static_cast<Args &&>(args)...))) {}

  template <class U, enable_if_t<detail::refers<T, U>, int> = 0>
  constexpr T &emplace(U &&from) noexcept(is_nothrow_constructible_v<T &, U>) {
    place_ = address(static_cast<U &&>(from));
    return *place_;
  }
  constexpr void reset() noexcept { place_ = nullptr; }
  constexpr void swap(optional &other) noexcept {
    T *old = place_;
    place_ = other.place_;
    other.place_ = old;
  }

  constexpr iterator begin() const noexcept { return place_; }
  constexpr iterator end() const noexcept {
    return place_ + (place_ != nullptr);
  }
  constexpr T *operator->() const noexcept {
    HEADSTART_EXPECT(place_ != nullptr, "this optional has no value");
    return place_;
  }
  [[nodiscard]] constexpr T &operator*() const noexcept {
    HEADSTART_EXPECT(place_ != nullptr, "this optional has no value");
    return *place_;
  }
  [[nodiscard]] constexpr explicit operator bool() const noexcept {
    return place_ != nullptr;
  }
  [[nodiscard]] constexpr bool has_value() const noexcept {
    return place_ != nullptr;
  }
  constexpr T &value() const {
    if (place_ == nullptr) {
      detail::raise<bad_optional_access>();
    }
    return *place_;
  }
  /// There is none for an array or a function, which can't be given back.
  template <class U = remove_cv_t<T>, class Value = remove_cv_t<T>>
  [[nodiscard]] constexpr Value value_or(U &&other) const {
    return place_ != nullptr ? static_cast<Value>(*place_)
                             : static_cast<Value>(static_cast<U &&>(other));
  }
  template <class F> constexpr auto and_then(F &&f) const {
    using result = remove_cvref_t<invoke_result_t<F, T &>>;
    static_assert(detail::is_optional<result>,
                  "the function for and_then has to give an optional");
    if (place_ == nullptr) { // Not with ?:, as in detail/optional.hpp.
      return result();
    }
    return detail::invoke(static_cast<F &&>(f), *place_);
  }
  template <class F> constexpr auto transform(F &&f) const {
    using result = optional<remove_cv_t<invoke_result_t<F, T &>>>;
    if (place_ == nullptr) {
      return result();
    }
    return result(detail::from_call{}, static_cast<F &&>(f), *place_);
  }
  template <class F, enable_if_t<is_invocable_v<F>, int> = 0>
  constexpr optional or_else(F &&f) const {
    return place_ != nullptr ? *this : static_cast<F &&>(f)();
  }

private:
  static constexpr T *address(T &value) noexcept {
    return __builtin_addressof(value);
  }
  T *place_ = nullptr;
};

template <class T>
constexpr auto swap(optional<T> &a,
                    optional<T> &b) noexcept(noexcept(a.swap(b)))
    -> enable_if_t<is_reference_v<T> ||
                   (is_constructible_v<T, T> && is_swappable_v<T>)> {
  a.swap(b);
}

/// An optional with a copy of this value. The number keeps it out of
/// make_optional<int &>(i), which means the next one.
template <int = 0, class T, bool Yes = __is_constructible(decay_t<T>, T),
          enable_if_t<Yes, int> = 0>
[[nodiscard]] constexpr optional<decay_t<T>> make_optional(T &&value) {
  return optional<decay_t<T>>(in_place, static_cast<T &&>(value));
}
/// An optional with a T that is made of these arguments.
template <
    class T, class... Args,
    enable_if_t<is_constructible_v<optional<T>, in_place_t, Args...>, int> = 0>
[[nodiscard]] constexpr optional<T> make_optional(Args &&...args) {
  return optional<T>(in_place, static_cast<Args &&>(args)...);
}
template <
    class T, class U, class... Args,
    enable_if_t<is_constructible_v<T, std::initializer_list<U> &, Args...>,
                int> = 0>
[[nodiscard]] constexpr optional<T> make_optional(std::initializer_list<U> list,
                                                  Args &&...args) {
  return optional<T>(in_place, list, static_cast<Args &&>(args)...);
}

// No value is less than every value. Two values compare as they do without an
// optional around them.
// NOLINTBEGIN(bugprone-macro-parentheses)
#define HEADSTART_OPTIONAL_RELATION(sign)                                      \
  template <class T, class U>                                                  \
  [[nodiscard]] constexpr auto operator sign(const optional<T> &a,             \
                                             const optional<U> &b)             \
      ->decltype(detail::as_bool(*a sign * b)) {                               \
    return a.has_value() && b.has_value() ? detail::as_bool(*a sign * b)       \
                                          : a.has_value() sign b.has_value();  \
  }                                                                            \
  template <class T, class U, enable_if_t<!detail::is_optional<U>, int> = 0>   \
  [[nodiscard]] constexpr auto operator sign(const optional<T> &a, const U &b) \
      ->decltype(detail::as_bool(*a sign b)) {                                 \
    return a.has_value() ? detail::as_bool(*a sign b) : false sign true;       \
  }                                                                            \
  template <class T, class U, enable_if_t<!detail::is_optional<T>, int> = 0>   \
  [[nodiscard]] constexpr auto operator sign(const T &a, const optional<U> &b) \
      ->decltype(detail::as_bool(a sign * b)) {                                \
    return b.has_value() ? detail::as_bool(a sign * b) : true sign false;      \
  }
HEADSTART_OPTIONAL_RELATION(==)
HEADSTART_OPTIONAL_RELATION(!=)
HEADSTART_OPTIONAL_RELATION(<)
HEADSTART_OPTIONAL_RELATION(>)
HEADSTART_OPTIONAL_RELATION(<=)
HEADSTART_OPTIONAL_RELATION(>=)

template <class T>
[[nodiscard]] constexpr bool operator==(const optional<T> &a,
                                        nullopt_t) noexcept {
  return !a.has_value();
}
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
template <class T, class U>
[[nodiscard]] constexpr auto operator<=>(const optional<T> &a,
                                         const optional<U> &b)
    -> detail::three_way_of<T, U> {
  return a.has_value() && b.has_value() ? *a <=> *b
                                        : a.has_value() <=> b.has_value();
}
template <class T, class U>
  requires(!detail::is_optional<U>)
[[nodiscard]] constexpr auto operator<=>(const optional<T> &a, const U &b)
    -> detail::three_way_of<T, U> {
  return a.has_value() ? *a <=> b : decltype(*a <=> b)::less;
}
template <class T>
[[nodiscard]] constexpr auto operator<=>(const optional<T> &a,
                                         nullopt_t) noexcept
    -> detail::known<std::strong_ordering, T> {
  return a.has_value() <=> false;
}
#endif
#define HEADSTART_NULLOPT_RELATION(sign)                                       \
  template <class T>                                                           \
  [[nodiscard]] constexpr bool operator sign(const optional<T> &a,             \
                                             nullopt_t) noexcept {             \
    return a.has_value() sign false;                                           \
  }                                                                            \
  template <class T>                                                           \
  [[nodiscard]] constexpr bool operator sign(nullopt_t,                        \
                                             const optional<T> &a) noexcept {  \
    return false sign a.has_value();                                           \
  }
HEADSTART_NULLOPT_RELATION(!=)
HEADSTART_NULLOPT_RELATION(<)
HEADSTART_NULLOPT_RELATION(>)
HEADSTART_NULLOPT_RELATION(<=)
HEADSTART_NULLOPT_RELATION(>=)
// NOLINTEND(bugprone-macro-parentheses)
template <class T>
[[nodiscard]] constexpr bool operator==(nullopt_t,
                                        const optional<T> &a) noexcept {
  return !a.has_value();
}

namespace detail {
template <class T, bool = __is_constructible(hash<remove_cv_t<T>>)>
struct hash_of_optional : no_hash {};
template <class T> struct hash_of_optional<T, true> {
  [[nodiscard]] constexpr size_t operator()(const optional<T> &value) const {
    return value.has_value() ? hash<remove_cv_t<T>>()(*value)
                             : static_cast<size_t>(-3333);
  }
};
} // namespace detail
template <class T> struct hash<optional<T>> : detail::hash_of_optional<T> {};

} // namespace HEADSTART_ABI
} // namespace headstart

HEADSTART_EXTENSIONS_OFF

#endif

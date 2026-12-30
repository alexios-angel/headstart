#ifndef HEADSTART_OPTIONAL_HPP
#define HEADSTART_OPTIONAL_HPP

#include "detail/construct.hpp"
#include "detail/hash.hpp"
#include "detail/invoke.hpp"
#include "detail/raise.hpp"
#include "detail/relations.hpp"
#include "detail/sequence.hpp"
#include "detail/special_members.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// A value that may be missing.

HEADSTART_EXTENSIONS_ON

namespace headstart {
inline namespace HEADSTART_ABI {

/// The optional without a value.
struct nullopt_t {
  constexpr explicit nullopt_t(detail::unmade) noexcept {}
};
inline constexpr nullopt_t nullopt{detail::unmade{}};

/// What value() throws when there is none.
class bad_optional_access : public exception {
public:
  constexpr bad_optional_access() noexcept = default;
  constexpr bad_optional_access(const bad_optional_access &) noexcept = default;
  bad_optional_access &
  operator=(const bad_optional_access &) noexcept = default;
  // GCC before version 13 finds it in a constant only if it has a body.
  // NOLINTNEXTLINE(modernize-use-equals-default)
  HEADSTART_CONSTEXPR20 ~bad_optional_access() override {}
  [[nodiscard]] HEADSTART_CONSTEXPR20 const char *
  what() const noexcept override {
    return "headstart::bad_optional_access";
  }
};

template <class T> class optional;

namespace detail {
/// Room for a T. The one with a destructor of its own is for a T that has to be
/// ended, which the optional does.
template <class T, bool = ends_as_bytes<T>> union maybe {
  char nothing;
  T value;
  constexpr maybe() noexcept : nothing(0) {}
  template <class... Args>
  constexpr explicit maybe(in_place_t, Args &&...args)
      : value(static_cast<Args &&>(args)...) {}
  template <class F, class... Args>
  constexpr maybe(from_call, F &&f, Args &&...args)
      : value(detail::invoke(static_cast<F &&>(f),
                             static_cast<Args &&>(args)...)) {}
};
template <class T> union maybe<T, false> {
  char nothing;
  T value;
  constexpr maybe() noexcept : nothing(0) {}
  template <class... Args>
  constexpr explicit maybe(in_place_t, Args &&...args)
      : value(static_cast<Args &&>(args)...) {}
  template <class F, class... Args>
  constexpr maybe(from_call, F &&f, Args &&...args)
      : value(detail::invoke(static_cast<F &&>(f),
                             static_cast<Args &&>(args)...)) {}
  HEADSTART_CONSTEXPR20 ~maybe() {}
};

template <class T> struct optional_storage {
  maybe<T> room;
  bool full = false;

  constexpr optional_storage() noexcept = default;
  constexpr explicit optional_storage(unmade) noexcept {}
  template <class... Args>
  constexpr explicit optional_storage(in_place_t, Args &&...args)
      : room(in_place, static_cast<Args &&>(args)...), full(true) {}
  template <class F, class... Args>
  constexpr optional_storage(from_call, F &&f, Args &&...args)
      : room(from_call{}, static_cast<F &&>(f), static_cast<Args &&>(args)...),
        full(true) {}

  template <class... Args> constexpr void make(Args &&...args) {
    if constexpr (is_written_whole<maybe<T>>) {
      room = maybe<T>(in_place, static_cast<Args &&>(args)...);
    } else {
      detail::make(__builtin_addressof(room.value),
                   static_cast<Args &&>(args)...);
    }
    full = true;
  }
  constexpr void reset() noexcept {
    if (full) {
      detail::unmake(room.value);
    }
    full = false;
  }

  template <class Other> constexpr void take(bool other_full, Other &&value) {
    if (!other_full) {
      reset();
    } else if (full) {
      room.value = static_cast<Other &&>(value);
    } else {
      make(static_cast<Other &&>(value));
    }
  }
  constexpr void make_from(const optional_storage &other) noexcept(
      is_nothrow_constructible_v<T, const T &>) {
    if (other.full) {
      make(other.room.value);
    }
  }
  constexpr void make_from(optional_storage &&other) noexcept(
      is_nothrow_constructible_v<T, T>) {
    if (other.full) {
      make(static_cast<T &&>(other.room.value));
    }
  }
  constexpr void assign_from(const optional_storage &other) noexcept(
      is_nothrow_constructible_v<T, const T &> &&
      detail::assigns_quietly<T &, const T &>) {
    take(other.full, other.room.value);
  }
  constexpr void assign_from(optional_storage &&other) noexcept(
      is_nothrow_constructible_v<T, T> && detail::assigns_quietly<T &, T>) {
    take(other.full, static_cast<T &&>(other.room.value));
  }
};

// A constant value is kept as one that can be changed, so that another one can
// take its place.
template <class T>
using optional_base =
    special_members<optional_storage<remove_cv_t<T>>, members_of<T>>;

template <class T> inline constexpr bool is_optional = false;
template <class T> inline constexpr bool is_optional<optional<T>> = true;

/// Whether a T can be made of a From itself, whatever its const and reference
/// are. Then an optional takes it as the value and not apart.
template <class T, class From>
inline constexpr bool takes_any =
    __is_constructible(T, From &) || __is_constructible(T, const From &) ||
    __is_constructible(T, From) || __is_constructible(T, const From) ||
    is_convertible_v<From &, T> || is_convertible_v<const From &, T> ||
    is_convertible_v<From, T> || is_convertible_v<const From, T>;
template <class T, class From>
inline constexpr bool assigns_any =
    __is_assignable(T &, From &) || __is_assignable(T &, const From &) ||
    __is_assignable(T &, From) || __is_assignable(T &, const From);

/// Whether an Optional may take a From as its value. This is asked before the
/// next one, which would ask a type that takes everything whether it takes the
/// optional, and so whether that can be copied.
template <class Optional, class From>
inline constexpr bool may_be_value =
    !is_same_v<remove_cvref_t<From>, in_place_t> &&
    !is_same_v<remove_cvref_t<From>, Optional>;
template <class T, class From>
inline constexpr bool optional_takes =
    !(is_same_v<remove_cv_t<T>, bool> && is_optional<remove_cvref_t<From>>) &&
    __is_constructible(T, From);
/// Whether an optional<T> takes the value of another optional.
template <class T, class U, class From, bool = is_same_v<T, U>>
inline constexpr bool optional_takes_other = false;
template <class T, class U, class From>
inline constexpr bool optional_takes_other<T, U, From, false> =
    __is_constructible(T, From) &&
    (is_same_v<remove_cv_t<T>, bool> || !takes_any<T, optional<U>>);
template <class T, class U, class From, bool = is_same_v<T, U>>
inline constexpr bool optional_assigns_other = false;
template <class T, class U, class From>
inline constexpr bool optional_assigns_other<T, U, From, false> =
    __is_constructible(T, From) && __is_assignable(T &, From) &&
    !takes_any<T, optional<U>> && !assigns_any<T, optional<U>>;

template <class T>
inline constexpr bool is_scalar_type =
    !__is_class(T) && !__is_union(T) && !is_reference_v<T>;

/// Whether an optional can hold a T.
template <class T>
inline constexpr bool can_be_optional =
    !is_reference_v<T> && !is_same_v<remove_cv_t<T>, in_place_t> &&
    !is_same_v<remove_cv_t<T>, nullopt_t> && is_destructible_v<T>;
template <class T, size_t N>
inline constexpr bool can_be_optional<T[N]> = false;
} // namespace detail

/// A T or nothing. `if (o)` asks whether there is a value, and `*o` is it.
template <class T> class optional : private detail::optional_base<T> {
  static_assert(detail::can_be_optional<T>,
                "an optional can't hold this type of value");
  using base = detail::optional_base<T>;

public:
  using value_type = T;
  using iterator = T *;
  using const_iterator = const T *;

  constexpr optional() noexcept = default;
  constexpr optional(nullopt_t) noexcept {}
  optional(const optional &) = default;
  optional(optional &&) = default;

  // Whether a T can be made is asked only after the first argument has fitted,
  // since T may be a class that isn't complete yet.
  template <class Tag, class... Args,
            enable_if_t<is_same_v<Tag, in_place_t>, int> = 0,
            enable_if_t<is_constructible_v<T, Args...>, int> = 0>
  constexpr explicit optional(Tag tag, Args &&...args)
      : base(tag, static_cast<Args &&>(args)...) {}
  template <
      class U, class... Args,
      enable_if_t<is_constructible_v<T, std::initializer_list<U> &, Args...>,
                  int> = 0>
  constexpr explicit optional(in_place_t, std::initializer_list<U> list,
                              Args &&...args)
      : base(in_place, list, static_cast<Args &&>(args)...) {}

  template <class U = remove_cv_t<T>,
            enable_if_t<detail::may_be_value<optional, U>, int> = 0,
            enable_if_t<detail::optional_takes<T, U>, int> = 0>
  constexpr explicit(!is_convertible_v<U, T>) optional(U &&from)
      : base(in_place, static_cast<U &&>(from)) {}
  template <class U,
            enable_if_t<detail::optional_takes_other<T, U, const U &>, int> = 0>
  constexpr explicit(!is_convertible_v<const U &, T>)
      optional(const optional<U> &other) {
    if (other.has_value()) {
      this->make(*other);
    }
  }
  template <class U,
            enable_if_t<detail::optional_takes_other<T, U, U>, int> = 0>
  constexpr explicit(!is_convertible_v<U, T>) optional(optional<U> &&other) {
    if (other.has_value()) {
      this->make(*static_cast<optional<U> &&>(other));
    }
  }
  /// With what a function gives, which is never copied.
  template <class Tag, class F, class... Args,
            enable_if_t<is_same_v<Tag, detail::from_call>, int> = 0>
  constexpr optional(Tag tag, F &&f, Args &&...args)
      : base(tag, static_cast<F &&>(f), static_cast<Args &&>(args)...) {}

  constexpr optional &operator=(nullopt_t) noexcept {
    this->base::reset();
    return *this;
  }
  optional &operator=(const optional &) = default;
  optional &operator=(optional &&) = default;
  template <
      class U = remove_cv_t<T>,
      enable_if_t<!is_same_v<remove_cvref_t<U>, optional> &&
                      !(detail::is_scalar_type<T> && is_same_v<T, decay_t<U>>),
                  int> = 0,
      enable_if_t<__is_constructible(T, U) && __is_assignable(T &, U), int> = 0>
  constexpr optional &operator=(U &&from) {
    this->take(true, static_cast<U &&>(from));
    return *this;
  }
  template <
      class U,
      enable_if_t<detail::optional_assigns_other<T, U, const U &>, int> = 0>
  constexpr optional &operator=(const optional<U> &other) {
    if (other.has_value()) {
      this->take(true, *other);
    } else {
      this->base::reset();
    }
    return *this;
  }
  template <class U,
            enable_if_t<detail::optional_assigns_other<T, U, U>, int> = 0>
  constexpr optional &operator=(optional<U> &&other) {
    if (other.has_value()) {
      this->take(true, *static_cast<optional<U> &&>(other));
    } else {
      this->base::reset();
    }
    return *this;
  }

  /// Ends the old value and makes a new one of these arguments.
  template <class... Args, enable_if_t<is_constructible_v<T, Args...>, int> = 0>
  constexpr T &emplace(Args &&...args) {
    this->base::reset();
    this->make(static_cast<Args &&>(args)...);
    return this->room.value;
  }
  template <
      class U, class... Args,
      enable_if_t<is_constructible_v<T, std::initializer_list<U> &, Args...>,
                  int> = 0>
  constexpr T &emplace(std::initializer_list<U> list, Args &&...args) {
    this->base::reset();
    this->make(list, static_cast<Args &&>(args)...);
    return this->room.value;
  }
  constexpr void reset() noexcept { this->base::reset(); }

  constexpr void
  swap(optional &other) noexcept(is_nothrow_move_constructible_v<T> &&
                                 is_nothrow_swappable_v<T>) {
    if (this->full && other.full) {
      detail::swap_values(this->room.value, other.room.value);
    } else if (this->full) {
      other.make(static_cast<T &&>(this->room.value));
      reset();
    } else if (other.full) {
      this->make(static_cast<T &&>(other.room.value));
      other.reset();
    }
  }

  // An optional is also a range of no or one value.
  constexpr iterator begin() noexcept { return at(); }
  constexpr const_iterator begin() const noexcept { return at(); }
  constexpr iterator end() noexcept { return at() + this->full; }
  constexpr const_iterator end() const noexcept { return at() + this->full; }

  constexpr const T *operator->() const noexcept {
    HEADSTART_EXPECT(this->full, "this optional has no value");
    return __builtin_addressof(this->room.value);
  }
  constexpr T *operator->() noexcept {
    HEADSTART_EXPECT(this->full, "this optional has no value");
    return __builtin_addressof(this->room.value);
  }
  [[nodiscard]] constexpr explicit operator bool() const noexcept {
    return this->full;
  }
  [[nodiscard]] constexpr bool has_value() const noexcept { return this->full; }

// Each of these is there four times: for an optional that is const or not, and
// for one that is a temporary, whose value may be moved from, or not.
#define HEADSTART_OPTIONAL_ACCESS(...)                                         \
  [[nodiscard]] constexpr T __VA_ARGS__ operator*() __VA_ARGS__ noexcept {     \
    HEADSTART_EXPECT(this->full, "this optional has no value");                \
    return static_cast<T __VA_ARGS__>(this->room.value);                       \
  }                                                                            \
  constexpr T __VA_ARGS__ value() __VA_ARGS__ {                                \
    if (!this->full) {                                                         \
      detail::raise<bad_optional_access>();                                    \
    }                                                                          \
    return static_cast<T __VA_ARGS__>(this->room.value);                       \
  }                                                                            \
  /* Calls the function with the value. It has to give an optional. */         \
  template <class F> constexpr auto and_then(F &&f) __VA_ARGS__ {              \
    using result = remove_cvref_t<invoke_result_t<F, T __VA_ARGS__>>;          \
    static_assert(detail::is_optional<result>,                                 \
                  "the function for and_then has to give an optional");        \
    return this->full                                                          \
               ? detail::invoke(static_cast<F &&>(f),                          \
                                static_cast<T __VA_ARGS__>(this->room.value))  \
               : result();                                                     \
  }                                                                            \
  /* Makes an optional of what the function gives for the value. */            \
  template <class F> constexpr auto transform(F &&f) __VA_ARGS__ {             \
    using result = optional<remove_cv_t<invoke_result_t<F, T __VA_ARGS__>>>;   \
    return this->full ? result(detail::from_call{}, static_cast<F &&>(f),      \
                               static_cast<T __VA_ARGS__>(this->room.value))   \
                      : result();                                              \
  }
  HEADSTART_OPTIONAL_ACCESS(&)
  HEADSTART_OPTIONAL_ACCESS(const &)
  HEADSTART_OPTIONAL_ACCESS(&&)
  HEADSTART_OPTIONAL_ACCESS(const &&)

  /// The value, or this one if there is none.
  template <class U = remove_cv_t<T>>
  [[nodiscard]] constexpr T value_or(U &&other) const & {
    return this->full ? this->room.value
                      : static_cast<T>(static_cast<U &&>(other));
  }
  template <class U = remove_cv_t<T>>
  [[nodiscard]] constexpr T value_or(U &&other) && {
    return this->full ? static_cast<T &&>(this->room.value)
                      : static_cast<T>(static_cast<U &&>(other));
  }
  /// This optional, or what the function gives if it has no value.
  template <class F,
            enable_if_t<__is_constructible(T, const T &) && is_invocable_v<F>,
                        int> = 0>
  constexpr optional or_else(F &&f) const & {
    return this->full ? *this : static_cast<F &&>(f)();
  }
  template <class F,
            enable_if_t<__is_constructible(T, T) && is_invocable_v<F>, int> = 0>
  constexpr optional or_else(F &&f) && {
    return this->full ? static_cast<optional &&>(*this)
                      : static_cast<F &&>(f)();
  }

private:
  constexpr T *at() noexcept { return __builtin_addressof(this->room.value); }
  constexpr const T *at() const noexcept {
    return __builtin_addressof(this->room.value);
  }
};
template <class T> optional(T) -> optional<T>;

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
    return place_ != nullptr ? detail::invoke(static_cast<F &&>(f), *place_)
                             : result();
  }
  template <class F> constexpr auto transform(F &&f) const {
    using result = optional<remove_cv_t<invoke_result_t<F, T &>>>;
    return place_ != nullptr
               ? result(detail::from_call{}, static_cast<F &&>(f), *place_)
               : result();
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
template <int = 0, class T,
          enable_if_t<__is_constructible(decay_t<T>, T), int> = 0>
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
      ->decltype(detail::truth(*a sign * b)) {                                 \
    return a.has_value() && b.has_value() ? detail::truth(*a sign * b)         \
                                          : a.has_value() sign b.has_value();  \
  }                                                                            \
  template <class T, class U, enable_if_t<!detail::is_optional<U>, int> = 0>   \
  [[nodiscard]] constexpr auto operator sign(const optional<T> &a, const U &b) \
      ->decltype(detail::truth(*a sign b)) {                                   \
    return a.has_value() ? detail::truth(*a sign b) : false sign true;         \
  }                                                                            \
  template <class T, class U, enable_if_t<!detail::is_optional<T>, int> = 0>   \
  [[nodiscard]] constexpr auto operator sign(const T &a, const optional<U> &b) \
      ->decltype(detail::truth(a sign * b)) {                                  \
    return b.has_value() ? detail::truth(a sign * b) : true sign false;        \
  }
HEADSTART_OPTIONAL_RELATION(==)
HEADSTART_OPTIONAL_RELATION(!=)
HEADSTART_OPTIONAL_RELATION(<)
HEADSTART_OPTIONAL_RELATION(>)
HEADSTART_OPTIONAL_RELATION(<=)
HEADSTART_OPTIONAL_RELATION(>=)
// NOLINTEND(bugprone-macro-parentheses)

template <class T>
[[nodiscard]] constexpr bool operator==(const optional<T> &a,
                                        nullopt_t) noexcept {
  return !a.has_value();
}
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
template <class T, class U>
  requires detail::three_way<T, U>
[[nodiscard]] constexpr auto operator<=>(const optional<T> &a,
                                         const optional<U> &b)
    -> decltype(*a <=> *b) {
  return a.has_value() && b.has_value() ? *a <=> *b
                                        : a.has_value() <=> b.has_value();
}
template <class T, class U>
  requires(!detail::is_optional<U>) && detail::three_way<T, U>
[[nodiscard]] constexpr auto operator<=>(const optional<T> &a, const U &b)
    -> decltype(*a <=> b) {
  return a.has_value() ? *a <=> b : decltype(*a <=> b)::less;
}
template <class T>
[[nodiscard]] constexpr auto operator<=>(const optional<T> &a,
                                         nullopt_t) noexcept ->
    typename detail::later<std::strong_ordering, T>::type {
  return a.has_value() <=> false;
}
#else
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
template <class T>
[[nodiscard]] constexpr bool operator==(nullopt_t,
                                        const optional<T> &a) noexcept {
  return !a.has_value();
}
#endif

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

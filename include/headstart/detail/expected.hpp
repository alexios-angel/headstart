#ifndef HEADSTART_DETAIL_EXPECTED_HPP
#define HEADSTART_DETAIL_EXPECTED_HPP

#include "expected_parts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The class expected.

HEADSTART_EXTENSIONS_ON

namespace headstart {
inline namespace HEADSTART_ABI {

/// A T, or an E that says why there is none. T may be void.
template <class T, class E>
class expected : private detail::expected_base<T, E> {
  using base = detail::expected_base<T, E>;
  using value_kind = detail::value_or_none<T>;
  static constexpr bool has_no_value = detail::is_void<T>;
  static_assert(detail::can_be_error<E>, "this type can't be an error");
  static_assert(!is_reference_v<T> && !is_same_v<remove_cv_t<T>, in_place_t> &&
                    !is_same_v<remove_cv_t<T>, unexpect_t> &&
                    !detail::is_unexpected<remove_cv_t<T>>,
                "an expected can't hold this type of value");

public:
  using value_type = T;
  using error_type = E;
  using unexpected_type = unexpected<E>;
  template <class U> using rebind = expected<U, error_type>;

  expected(const expected &) = default;
  expected(expected &&) = default;

  template <class U = value_kind, bool Yes = __is_constructible(U),
            enable_if_t<Yes, int> = 0>
  constexpr expected() noexcept(is_nothrow_constructible_v<U>)
      : base(in_place) {}

  template <class U = remove_cv_t<value_kind>,
            enable_if_t<detail::may_be_result<expected, U>, int> = 0,
            enable_if_t<is_constructible_v<value_kind, U>, int> = 0>
  constexpr explicit(!is_convertible_v<U, value_kind>)
      expected(U &&value) noexcept(is_nothrow_constructible_v<value_kind, U>)
      : base(in_place, static_cast<U &&>(value)) {}

  template <
      class U, class G,
      enable_if_t<detail::expected_takes_other<
                      T, E, U, G, detail::value_or_none<U> const &, const G &>,
                  int> = 0>
  constexpr explicit(
      !is_convertible_v<const detail::value_or_none<U> &, value_kind> ||
      !is_convertible_v<const G &, E>) expected(const expected<U, G> &other)
      : base(detail::unmade{}) {
    take_other(other);
  }
  template <class U, class G,
            enable_if_t<detail::expected_takes_other<
                            T, E, U, G, detail::value_or_none<U>, G>,
                        int> = 0>
  constexpr explicit(!is_convertible_v<detail::value_or_none<U>, value_kind> ||
                     !is_convertible_v<G, E>) expected(expected<U, G> &&other)
      : base(detail::unmade{}) {
    take_other(static_cast<expected<U, G> &&>(other));
  }

  template <class G, enable_if_t<is_constructible_v<E, const G &>, int> = 0>
  constexpr explicit(!is_convertible_v<const G &, E>)
      expected(const unexpected<G> &error) noexcept(
          is_nothrow_constructible_v<E, const G &>)
      : base(unexpect, error.error()) {}
  template <class G, enable_if_t<is_constructible_v<E, G>, int> = 0>
  constexpr explicit(!is_convertible_v<G, E>)
      expected(unexpected<G> &&error) noexcept(is_nothrow_constructible_v<E, G>)
      : base(unexpect, static_cast<G &&>(error.error())) {}

  // Whether a value can be made is asked only after the first argument has
  // fitted, since it may be of a class that isn't complete yet.
  template <class Tag, class... Args,
            enable_if_t<is_same_v<Tag, in_place_t>, int> = 0,
            enable_if_t<has_no_value ? sizeof...(Args) == 0
                                     : is_constructible_v<value_kind, Args...>,
                        int> = 0>
  constexpr explicit expected(Tag tag, Args &&...args) noexcept(
      is_nothrow_constructible_v<value_kind, Args...>)
      : base(tag, static_cast<Args &&>(args)...) {}
  template <class U, class... Args,
            enable_if_t<is_constructible_v<
                            value_kind, std::initializer_list<U> &, Args...> &&
                            !has_no_value,
                        int> = 0>
  constexpr explicit expected(in_place_t, std::initializer_list<U> list,
                              Args &&...args)
      : base(in_place, list, static_cast<Args &&>(args)...) {}
  template <class Tag, class... Args,
            enable_if_t<is_same_v<Tag, unexpect_t>, int> = 0,
            enable_if_t<is_constructible_v<E, Args...>, int> = 0>
  constexpr explicit expected(Tag tag, Args &&...args) noexcept(
      is_nothrow_constructible_v<E, Args...>)
      : base(tag, static_cast<Args &&>(args)...) {}
  template <
      class U, class... Args,
      enable_if_t<is_constructible_v<E, std::initializer_list<U> &, Args...>,
                  int> = 0>
  constexpr explicit expected(unexpect_t, std::initializer_list<U> list,
                              Args &&...args)
      : base(unexpect, list, static_cast<Args &&>(args)...) {}
  /// With what a function gives, which is never copied.
  template <class Tag, class Which, class F, class... Args,
            enable_if_t<is_same_v<Tag, detail::from_call>, int> = 0>
  constexpr expected(Tag tag, Which which, F &&f, Args &&...args)
      : base(tag, which, static_cast<F &&>(f), static_cast<Args &&>(args)...) {}

  expected &operator=(const expected &) = default;
  expected &operator=(expected &&) = default;
  template <class U = remove_cv_t<value_kind>,
            enable_if_t<!is_same_v<remove_cvref_t<U>, expected> &&
                            !detail::is_unexpected<remove_cvref_t<U>> &&
                            !has_no_value,
                        int> = 0,
            bool Yes = is_constructible_v<value_kind, U> &&
                       __is_assignable(value_kind &, U) &&
                       (is_nothrow_constructible_v<value_kind, U> ||
                        is_nothrow_move_constructible_v<value_kind> ||
                        is_nothrow_move_constructible_v<E>),
            enable_if_t<Yes, int> = 0>
  constexpr expected &operator=(U &&value) {
    this->assign_value(static_cast<U &&>(value));
    return *this;
  }
  template <class G,
            bool Yes = is_constructible_v<E, const G &> &&
                       __is_assignable(E &, const G &) &&
                       (has_no_value ||
                        is_nothrow_constructible_v<E, const G &> ||
                        is_nothrow_move_constructible_v<value_kind> ||
                        is_nothrow_move_constructible_v<E>),
            enable_if_t<Yes, int> = 0>
  constexpr expected &operator=(const unexpected<G> &error) {
    this->assign_error(error.error());
    return *this;
  }
  template <class G,
            bool Yes = is_constructible_v<E, G> && __is_assignable(E &, G) &&
                       (has_no_value || is_nothrow_constructible_v<E, G> ||
                        is_nothrow_move_constructible_v<value_kind> ||
                        is_nothrow_move_constructible_v<E>),
            enable_if_t<Yes, int> = 0>
  constexpr expected &operator=(unexpected<G> &&error) {
    this->assign_error(static_cast<G &&>(error.error()));
    return *this;
  }

  /// Ends the old value or error and makes a value of these arguments.
  template <class... Args,
            enable_if_t<has_no_value
                            ? sizeof...(Args) == 0
                            : is_nothrow_constructible_v<value_kind, Args...>,
                        int> = 0>
  constexpr decltype(auto) emplace(Args &&...args) noexcept {
    this->base::reset();
    this->make(in_place, static_cast<Args &&>(args)...);
    if constexpr (!has_no_value) {
      return static_cast<value_kind &>(this->room.value);
    }
  }
  template <class U, class... Args,
            enable_if_t<is_nothrow_constructible_v<
                            value_kind, std::initializer_list<U> &, Args...> &&
                            !has_no_value,
                        int> = 0>
  constexpr value_kind &emplace(std::initializer_list<U> list,
                                Args &&...args) noexcept {
    this->base::reset();
    this->make(in_place, list, static_cast<Args &&>(args)...);
    return this->room.value;
  }

  template <
      class U = value_kind,
      enable_if_t<is_swappable_v<U> && is_swappable_v<E> &&
                      is_constructible_v<U, U> && is_constructible_v<E, E> &&
                      (is_nothrow_move_constructible_v<U> ||
                       is_nothrow_move_constructible_v<E>),
                  int> = 0>
  constexpr void swap(expected &other) noexcept(
      is_nothrow_move_constructible_v<U> && is_nothrow_swappable_v<U> &&
      is_nothrow_move_constructible_v<E> && is_nothrow_swappable_v<E>) {
    if (this->good != other.good) {
      this->good ? this->swap_kinds(other) : other.swap_kinds(*this);
    } else if (this->good) {
      detail::swap_values(this->room.value, other.room.value);
    } else {
      detail::swap_values(this->room.error, other.room.error);
    }
  }

  template <class U = T, enable_if_t<!detail::is_void<U>, int> = 0>
  constexpr const U *operator->() const noexcept {
    HEADSTART_EXPECT(this->good, "this expected has an error");
    return __builtin_addressof(this->room.value);
  }
  template <class U = T, enable_if_t<!detail::is_void<U>, int> = 0>
  constexpr U *operator->() noexcept {
    HEADSTART_EXPECT(this->good, "this expected has an error");
    return __builtin_addressof(this->room.value);
  }
  [[nodiscard]] constexpr explicit operator bool() const noexcept {
    return this->good;
  }
  [[nodiscard]] constexpr bool has_value() const noexcept { return this->good; }

// Each of these is there four times: for an expected that is const or not, and
// for one that is a temporary, whose value may be moved from, or not. A void
// value is passed to no function and given back as void.
#define HEADSTART_EXPECTED_ACCESS(...)                                         \
  constexpr conditional_t<has_no_value, void, value_kind __VA_ARGS__>          \
  operator*() __VA_ARGS__ noexcept {                                           \
    HEADSTART_EXPECT(this->good, "this expected has an error");                \
    if constexpr (!has_no_value) {                                             \
      return static_cast<value_kind __VA_ARGS__>(this->room.value);            \
    }                                                                          \
  }                                                                            \
  constexpr conditional_t<has_no_value, void, value_kind __VA_ARGS__> value()  \
      __VA_ARGS__ {                                                            \
    if (!this->good) {                                                         \
      detail::raise<bad_expected_access<E>>(                                   \
          static_cast<conditional_t<is_lvalue_reference_v<E __VA_ARGS__>,      \
                                    const E &, E __VA_ARGS__>>(                \
              this->room.error));                                              \
    }                                                                          \
    if constexpr (!has_no_value) {                                             \
      return static_cast<value_kind __VA_ARGS__>(this->room.value);            \
    }                                                                          \
  }                                                                            \
  [[nodiscard]] constexpr E __VA_ARGS__ error() __VA_ARGS__ noexcept {         \
    HEADSTART_EXPECT(!this->good, "this expected has no error");               \
    return static_cast<E __VA_ARGS__>(this->room.error);                       \
  }                                                                            \
  /* The next four don't choose with ?:, out of which Visual Studio moves      \
     what a function gives. */                                                 \
  /* Calls the function with the value. It has to give an expected. */         \
  template <class F, class G = E,                                              \
            enable_if_t<is_constructible_v<G, G __VA_ARGS__>, int> = 0>        \
  constexpr auto and_then(F &&f) __VA_ARGS__ {                                 \
    using result = remove_cvref_t<result_of<F, value_kind __VA_ARGS__>>;       \
    static_assert(detail::is_expected<result>,                                 \
                  "the function for and_then has to give an expected");        \
    if (!this->good) {                                                         \
      return result(unexpect, static_cast<E __VA_ARGS__>(this->room.error));   \
    }                                                                          \
    return call(static_cast<F &&>(f),                                          \
                static_cast<value_kind __VA_ARGS__>(this->room.value));        \
  }                                                                            \
  /* Calls the function with the error. It has to give an expected. */         \
  template <class F, class U = value_kind,                                     \
            enable_if_t<is_constructible_v<U, U __VA_ARGS__>, int> = 0>        \
  constexpr auto or_else(F &&f) __VA_ARGS__ {                                  \
    using result = remove_cvref_t<invoke_result_t<F, E __VA_ARGS__>>;          \
    static_assert(detail::is_expected<result>,                                 \
                  "the function for or_else has to give an expected");         \
    if (this->good) {                                                          \
      return keep_value<result>(                                               \
          static_cast<value_kind __VA_ARGS__>(this->room.value));              \
    }                                                                          \
    return detail::invoke(static_cast<F &&>(f),                                \
                          static_cast<E __VA_ARGS__>(this->room.error));       \
  }                                                                            \
  /* Makes an expected of what the function gives for the value. */            \
  template <class F, class G = E,                                              \
            enable_if_t<is_constructible_v<G, G __VA_ARGS__>, int> = 0>        \
  constexpr auto transform(F &&f) __VA_ARGS__ {                                \
    using result =                                                             \
        expected<remove_cv_t<result_of<F, value_kind __VA_ARGS__>>, E>;        \
    if (!this->good) {                                                         \
      return result(unexpect, static_cast<E __VA_ARGS__>(this->room.error));   \
    }                                                                          \
    return make_with<result>(                                                  \
        static_cast<F &&>(f),                                                  \
        static_cast<value_kind __VA_ARGS__>(this->room.value));                \
  }                                                                            \
  /* The same for the error. */                                                \
  template <class F, class U = value_kind,                                     \
            enable_if_t<is_constructible_v<U, U __VA_ARGS__>, int> = 0>        \
  constexpr auto transform_error(F &&f) __VA_ARGS__ {                          \
    using result =                                                             \
        expected<T, remove_cv_t<invoke_result_t<F, E __VA_ARGS__>>>;           \
    if (this->good) {                                                          \
      return keep_value<result>(                                               \
          static_cast<value_kind __VA_ARGS__>(this->room.value));              \
    }                                                                          \
    return result(detail::from_call{}, unexpect, static_cast<F &&>(f),         \
                  static_cast<E __VA_ARGS__>(this->room.error));               \
  }
  HEADSTART_EXPECTED_ACCESS(&)
  HEADSTART_EXPECTED_ACCESS(const &)
  HEADSTART_EXPECTED_ACCESS(&&)
  HEADSTART_EXPECTED_ACCESS(const &&)

  /// The value, or this one if there is an error.
  template <class U = remove_cv_t<value_kind>>
  [[nodiscard]] constexpr value_kind value_or(U &&other) const & {
    static_assert(!has_no_value, "void has no value");
    return this->good ? this->room.value
                      : static_cast<value_kind>(static_cast<U &&>(other));
  }
  template <class U = remove_cv_t<value_kind>>
  [[nodiscard]] constexpr value_kind value_or(U &&other) && {
    static_assert(!has_no_value, "void has no value");
    return this->good ? static_cast<value_kind &&>(this->room.value)
                      : static_cast<value_kind>(static_cast<U &&>(other));
  }
  /// The error, or this one if there is a value.
  template <class G = E> [[nodiscard]] constexpr E error_or(G &&other) const & {
    return this->good ? static_cast<E>(static_cast<G &&>(other))
                      : this->room.error;
  }
  template <class G = E> [[nodiscard]] constexpr E error_or(G &&other) && {
    return this->good ? static_cast<E>(static_cast<G &&>(other))
                      : static_cast<E &&>(this->room.error);
  }

private:
  template <class U, class G> friend class expected;

  template <class F, class Value>
  static constexpr decltype(auto) call(F &&f, [[maybe_unused]] Value &&value) {
    if constexpr (has_no_value) {
      return detail::invoke(static_cast<F &&>(f));
    } else {
      return detail::invoke(static_cast<F &&>(f), static_cast<Value &&>(value));
    }
  }
  template <class F, class Value>
  using result_of = decltype(call(declval<F>(), declval<Value>()));

  template <class Result, class F, class Value>
  static constexpr Result make_with(F &&f, [[maybe_unused]] Value &&value) {
    if constexpr (detail::is_void<typename Result::value_type>) {
      call(static_cast<F &&>(f), static_cast<Value &&>(value));
      return Result();
    } else if constexpr (has_no_value) {
      return Result(detail::from_call{}, in_place, static_cast<F &&>(f));
    } else {
      return Result(detail::from_call{}, in_place, static_cast<F &&>(f),
                    static_cast<Value &&>(value));
    }
  }
  template <class Result, class Value>
  static constexpr Result keep_value([[maybe_unused]] Value &&value) {
    if constexpr (has_no_value) {
      return Result();
    } else {
      return Result(in_place, static_cast<Value &&>(value));
    }
  }
  template <class Other> constexpr void take_other(Other &&other) {
    if (other.good) {
      this->make(in_place, static_cast<Other &&>(other).room.value);
    } else {
      this->make(unexpect, static_cast<Other &&>(other).room.error);
    }
  }
};

template <class T, class E>
constexpr auto swap(expected<T, E> &a,
                    expected<T, E> &b) noexcept(noexcept(a.swap(b)))
    -> decltype(a.swap(b)) {
  a.swap(b);
}

} // namespace HEADSTART_ABI
} // namespace headstart

HEADSTART_EXTENSIONS_OFF

#endif

#ifndef HEADSTART_EXPECTED_HPP
#define HEADSTART_EXPECTED_HPP

#include "detail/construct.hpp"
#include "detail/invoke.hpp"
#include "detail/raise.hpp"
#include "detail/sequence.hpp"
#include "detail/special_members.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// A value, or the error that came in its place.

HEADSTART_EXTENSIONS_ON

namespace headstart {
inline namespace HEADSTART_ABI {

/// Says to a constructor that an error comes next.
struct unexpect_t {
  explicit unexpect_t() = default;
};
inline constexpr unexpect_t unexpect{};

template <class T, class E> class expected;
template <class E> class unexpected;

namespace detail {
template <class T> inline constexpr bool is_unexpected = false;
template <class E> inline constexpr bool is_unexpected<unexpected<E>> = true;
template <class T> inline constexpr bool is_expected = false;
template <class T, class E>
inline constexpr bool is_expected<expected<T, E>> = true;
template <class T> inline constexpr bool is_void = is_same_v<T, void>;

/// Whether a type can be the error of an expected.
template <class E>
inline constexpr bool can_be_error =
    (__is_class(E) || __is_union(E) || is_constructible_v<E, const E &> ||
     is_constructible_v<E, E>) &&
    is_same_v<E, decay_t<E>> && !is_unexpected<E> && !is_void<E>;
} // namespace detail

/// An error on its way into an expected: `return unexpected(error);`.
template <class E> class unexpected {
  static_assert(detail::can_be_error<E>, "this type can't be an error");

public:
  unexpected(const unexpected &) = default;
  unexpected(unexpected &&) = default;
  template <class From = E,
            enable_if_t<!is_same_v<remove_cvref_t<From>, unexpected> &&
                            !is_same_v<remove_cvref_t<From>, in_place_t> &&
                            is_constructible_v<E, From>,
                        int> = 0>
  constexpr explicit unexpected(From &&error) noexcept(
      is_nothrow_constructible_v<E, From>)
      : error_(static_cast<From &&>(error)) {}
  template <class... Args, enable_if_t<is_constructible_v<E, Args...>, int> = 0>
  constexpr explicit unexpected(in_place_t, Args &&...args) noexcept(
      is_nothrow_constructible_v<E, Args...>)
      : error_(static_cast<Args &&>(args)...) {}
  template <
      class U, class... Args,
      enable_if_t<is_constructible_v<E, std::initializer_list<U> &, Args...>,
                  int> = 0>
  constexpr explicit unexpected(in_place_t, std::initializer_list<U> list,
                                Args &&...args)
      : error_(list, static_cast<Args &&>(args)...) {}
  unexpected &operator=(const unexpected &) = default;
  unexpected &operator=(unexpected &&) = default;

  [[nodiscard]] constexpr const E &error() const & noexcept { return error_; }
  [[nodiscard]] constexpr E &error() & noexcept { return error_; }
  [[nodiscard]] constexpr const E &&error() const && noexcept {
    return static_cast<const E &&>(error_);
  }
  [[nodiscard]] constexpr E &&error() && noexcept {
    return static_cast<E &&>(error_);
  }

  constexpr void swap(unexpected &other) noexcept(is_nothrow_swappable_v<E>) {
    static_assert(is_swappable_v<E>, "these errors can't be swapped");
    detail::swap_values(error_, other.error_);
  }
  template <class F>
  [[nodiscard]] friend constexpr bool operator==(const unexpected &a,
                                                 const unexpected<F> &b) {
    return detail::truth(a.error() == b.error());
  }
#if !HEADSTART_SPACESHIP
  template <class F>
  [[nodiscard]] friend constexpr bool operator!=(const unexpected &a,
                                                 const unexpected<F> &b) {
    return !(a == b);
  }
#endif

private:
  E error_;
};
template <class E> unexpected(E) -> unexpected<E>;
template <class E, enable_if_t<is_swappable_v<E>, int> = 0>
constexpr void swap(unexpected<E> &a,
                    unexpected<E> &b) noexcept(noexcept(a.swap(b))) {
  a.swap(b);
}

/// What value() throws when there is an error in its place.
template <class E> class bad_expected_access;
template <>
class HEADSTART_ONE_PER_PROGRAM bad_expected_access<void> : public exception {
public:
  [[nodiscard]] HEADSTART_CONSTEXPR20 const char *
  what() const noexcept override {
    return "headstart::bad_expected_access";
  }

protected:
  constexpr bad_expected_access() noexcept = default;
  constexpr bad_expected_access(const bad_expected_access &) noexcept = default;
  constexpr bad_expected_access(bad_expected_access &&) noexcept = default;
  bad_expected_access &
  operator=(const bad_expected_access &) noexcept = default;
  bad_expected_access &operator=(bad_expected_access &&) noexcept = default;
  // GCC before version 13 finds it in a constant only if it has a body.
  // NOLINTNEXTLINE(modernize-use-equals-default)
  HEADSTART_CONSTEXPR20 ~bad_expected_access() override {}
};
template <class E>
class HEADSTART_ONE_PER_PROGRAM bad_expected_access
    : public bad_expected_access<void> {
public:
  constexpr explicit bad_expected_access(E error)
      : error_(static_cast<E &&>(error)) {}
  [[nodiscard]] constexpr const E &error() const & noexcept { return error_; }
  [[nodiscard]] constexpr E &error() & noexcept { return error_; }
  [[nodiscard]] constexpr const E &&error() const && noexcept {
    return static_cast<const E &&>(error_);
  }
  [[nodiscard]] constexpr E &&error() && noexcept {
    return static_cast<E &&>(error_);
  }

private:
  E error_;
};

namespace detail {
/// The value of an expected<void, E>.
struct no_value {};
template <class T> using value_or_none = conditional_t<is_void<T>, no_value, T>;

/// Room for a value or an error. The one with a destructor of its own is for
/// types that have to be ended, which the expected does.
template <class T, class E, bool = ends_as_bytes<T> && ends_as_bytes<E>>
union either {
  char nothing;
  T value;
  E error;
  constexpr explicit either(unmade) noexcept : nothing(0) {}
  template <class... Args>
  constexpr explicit either(in_place_t, Args &&...args)
      : value(static_cast<Args &&>(args)...) {}
  template <class... Args>
  constexpr explicit either(unexpect_t, Args &&...args)
      : error(static_cast<Args &&>(args)...) {}
  template <class F, class... Args>
  constexpr either(from_call, in_place_t, F &&f, Args &&...args)
      : value(detail::invoke(static_cast<F &&>(f),
                             static_cast<Args &&>(args)...)) {}
  template <class F, class... Args>
  constexpr either(from_call, unexpect_t, F &&f, Args &&...args)
      : error(detail::invoke(static_cast<F &&>(f),
                             static_cast<Args &&>(args)...)) {}
};
template <class T, class E> union either<T, E, false> {
  char nothing;
  T value;
  E error;
  constexpr explicit either(unmade) noexcept : nothing(0) {}
  template <class... Args>
  constexpr explicit either(in_place_t, Args &&...args)
      : value(static_cast<Args &&>(args)...) {}
  template <class... Args>
  constexpr explicit either(unexpect_t, Args &&...args)
      : error(static_cast<Args &&>(args)...) {}
  template <class F, class... Args>
  constexpr either(from_call, in_place_t, F &&f, Args &&...args)
      : value(detail::invoke(static_cast<F &&>(f),
                             static_cast<Args &&>(args)...)) {}
  template <class F, class... Args>
  constexpr either(from_call, unexpect_t, F &&f, Args &&...args)
      : error(detail::invoke(static_cast<F &&>(f),
                             static_cast<Args &&>(args)...)) {}
  HEADSTART_CONSTEXPR20 ~either() {}
};

template <class T, class E> struct expected_storage {
  either<T, E> room;
  bool good = true;

  constexpr expected_storage() : room(in_place) {}
  constexpr explicit expected_storage(unmade) noexcept : room(unmade{}) {}
  template <class... Args>
  constexpr explicit expected_storage(in_place_t, Args &&...args)
      : room(in_place, static_cast<Args &&>(args)...) {}
  template <class... Args>
  constexpr explicit expected_storage(unexpect_t, Args &&...args)
      : room(unexpect, static_cast<Args &&>(args)...), good(false) {}
  template <class Which, class... Args>
  constexpr expected_storage(from_call, Which which, Args &&...args)
      : room(from_call{}, which, static_cast<Args &&>(args)...),
        good(is_same_v<Which, in_place_t>) {}

  /// Begins a value or an error in a room that is empty.
  template <class Which, class... Args>
  constexpr void make(Which which, Args &&...args) {
    if constexpr (is_written_whole<either<T, E>>) {
      room = either<T, E>(which, static_cast<Args &&>(args)...);
    } else if constexpr (is_same_v<Which, in_place_t>) {
      detail::make(__builtin_addressof(room.value),
                   static_cast<Args &&>(args)...);
    } else {
      detail::make(__builtin_addressof(room.error),
                   static_cast<Args &&>(args)...);
    }
    good = is_same_v<Which, in_place_t>;
  }
  constexpr void reset() noexcept {
    if (good) {
      detail::unmake(room.value);
    } else {
      detail::unmake(room.error);
    }
  }
  constexpr T &get(in_place_t) noexcept { return room.value; }
  constexpr E &get(unexpect_t) noexcept { return room.error; }

  /// Puts a value in place of an error, or the other way round. If the new one
  /// can't be made, the old one stays.
  template <class Which, class Old, class From>
  constexpr void replace(Which which, Old old, From &&from) {
    using wanted = remove_cvref_t<decltype(get(which))>;
    using given = remove_cvref_t<decltype(get(old))>;
    if constexpr (is_nothrow_constructible_v<wanted, From>) {
      detail::unmake(get(old));
      make(which, static_cast<From &&>(from));
    } else if constexpr (is_nothrow_move_constructible_v<wanted>) {
      wanted made(static_cast<From &&>(from));
      detail::unmake(get(old));
      make(which, static_cast<wanted &&>(made));
    } else {
      given saved(static_cast<given &&>(get(old)));
      detail::unmake(get(old));
      restorer<Old, given> guard{*this, old, saved};
      make(which, static_cast<From &&>(from));
      guard.done = true;
    }
  }
  template <class Old, class Given> struct restorer {
    expected_storage &storage;
    Old old;
    Given &saved;
    bool done = false;
    HEADSTART_CONSTEXPR20 ~restorer() {
      if (!done) {
        storage.make(old, static_cast<Given &&>(saved));
      }
    }
  };

  /// Exchanges the value here with the error of another one.
  constexpr void swap_kinds(expected_storage &other) {
    if constexpr (is_nothrow_move_constructible_v<T> &&
                  is_nothrow_move_constructible_v<E>) {
      E saved(static_cast<E &&>(other.room.error));
      detail::unmake(other.room.error);
      other.make(in_place, static_cast<T &&>(room.value));
      detail::unmake(room.value);
      make(unexpect, static_cast<E &&>(saved));
    } else if constexpr (is_nothrow_move_constructible_v<E>) {
      E saved(static_cast<E &&>(other.room.error));
      detail::unmake(other.room.error);
      restorer<unexpect_t, E> guard{other, unexpect, saved};
      other.make(in_place, static_cast<T &&>(room.value));
      guard.done = true;
      detail::unmake(room.value);
      make(unexpect, static_cast<E &&>(saved));
    } else {
      T saved(static_cast<T &&>(room.value));
      detail::unmake(room.value);
      restorer<in_place_t, T> guard{*this, in_place, saved};
      make(unexpect, static_cast<E &&>(other.room.error));
      guard.done = true;
      detail::unmake(other.room.error);
      other.make(in_place, static_cast<T &&>(saved));
    }
  }

  template <class From> constexpr void assign_value(From &&from) {
    if (good) {
      room.value = static_cast<From &&>(from);
    } else {
      replace(in_place, unexpect, static_cast<From &&>(from));
    }
  }
  template <class From> constexpr void assign_error(From &&from) {
    if (good) {
      replace(unexpect, in_place, static_cast<From &&>(from));
    } else {
      room.error = static_cast<From &&>(from);
    }
  }

  constexpr void make_from(const expected_storage &other) noexcept(
      is_nothrow_constructible_v<T, const T &> &&
      is_nothrow_constructible_v<E, const E &>) {
    if (other.good) {
      make(in_place, other.room.value);
    } else {
      make(unexpect, other.room.error);
    }
  }
  constexpr void make_from(expected_storage &&other) noexcept(
      is_nothrow_constructible_v<T, T> && is_nothrow_constructible_v<E, E>) {
    if (other.good) {
      make(in_place, static_cast<T &&>(other.room.value));
    } else {
      make(unexpect, static_cast<E &&>(other.room.error));
    }
  }
  constexpr void assign_from(const expected_storage &other) noexcept(
      is_nothrow_constructible_v<T, const T &> &&
      detail::assigns_quietly<T &, const T &> &&
      is_nothrow_constructible_v<E, const E &> &&
      detail::assigns_quietly<E &, const E &>) {
    if (other.good) {
      assign_value(other.room.value);
    } else {
      assign_error(other.room.error);
    }
  }
  constexpr void assign_from(expected_storage &&other) noexcept(
      is_nothrow_constructible_v<T, T> && detail::assigns_quietly<T &, T> &&
      is_nothrow_constructible_v<E, E> && detail::assigns_quietly<E &, E>) {
    if (other.good) {
      assign_value(static_cast<T &&>(other.room.value));
    } else {
      assign_error(static_cast<E &&>(other.room.error));
    }
  }
};

/// An expected can only be assigned if one of its types can be replaced
/// without an error, so that it never ends up with neither.
template <class T, class E> struct expected_members : members_of<T, E> {
  using all = members_of<T, E>;
  static constexpr bool can_replace =
      is_nothrow_move_constructible_v<T> || is_nothrow_move_constructible_v<E>;
  static constexpr way copy_assign =
      can_replace ? all::copy_assign : way::never;
  static constexpr way move_assign =
      can_replace ? all::move_assign : way::never;
};
template <class T, class E>
using expected_base =
    special_members<expected_storage<remove_cv_t<value_or_none<T>>, E>,
                    expected_members<value_or_none<T>, E>>;

template <class T, class From>
inline constexpr bool takes_expected =
    is_constructible_v<T, From &> || is_constructible_v<T, From> ||
    is_constructible_v<T, const From &> || is_constructible_v<T, const From> ||
    is_convertible_v<From &, T> || is_convertible_v<From, T> ||
    is_convertible_v<const From &, T> || is_convertible_v<const From, T>;
/// Whether an expected<T, E> can be made of an expected<U, G>. VU and VG are
/// the two with the const and the reference of the argument.
template <class T, class E, class U, class G, class VU, class VG,
          bool = is_same_v<T, U> && is_same_v<E, G>>
inline constexpr bool expected_takes_other = false;
template <class T, class E, class U, class G, class VU, class VG>
inline constexpr bool expected_takes_other<T, E, U, G, VU, VG, false> =
    is_constructible_v<E, VG> && is_constructible_v<T, VU> &&
    (is_same_v<remove_cv_t<T>, bool> || !takes_expected<T, expected<U, G>>) &&
    !is_constructible_v<unexpected<E>, expected<U, G> &> &&
    !is_constructible_v<unexpected<E>, expected<U, G>> &&
    !is_constructible_v<unexpected<E>, const expected<U, G> &> &&
    !is_constructible_v<unexpected<E>, const expected<U, G>>;
template <class E, class G, class VU, class VG>
inline constexpr bool expected_takes_other<void, E, void, G, VU, VG, false> =
    is_constructible_v<E, VG> &&
    !is_constructible_v<unexpected<E>, expected<void, G> &> &&
    !is_constructible_v<unexpected<E>, expected<void, G>> &&
    !is_constructible_v<unexpected<E>, const expected<void, G> &> &&
    !is_constructible_v<unexpected<E>, const expected<void, G>>;

/// Whether an Expected may take a From as its value. This is asked before
/// whether it can, as a type that takes everything would ask the Expected back.
template <class Expected, class From, class Plain = remove_cvref_t<From>>
inline constexpr bool may_be_result =
    !is_void<typename Expected::value_type> && !is_same_v<Plain, Expected> &&
    !is_same_v<Plain, in_place_t> && !is_same_v<Plain, unexpect_t> &&
    !is_unexpected<Plain> &&
    !(is_same_v<remove_cv_t<typename Expected::value_type>, bool> &&
      is_expected<Plain>);
} // namespace detail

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

  template <class U = value_kind, enable_if_t<__is_constructible(U), int> = 0>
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
  template <
      class U, class... Args,
      enable_if_t<!has_no_value &&
                      is_constructible_v<value_kind, std::initializer_list<U> &,
                                         Args...>,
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
  template <
      class U = remove_cv_t<value_kind>,
      enable_if_t<!has_no_value && !is_same_v<remove_cvref_t<U>, expected> &&
                      !detail::is_unexpected<remove_cvref_t<U>>,
                  int> = 0,
      enable_if_t<is_constructible_v<value_kind, U> &&__is_assignable(
                      value_kind &, U) &&
                      (is_nothrow_constructible_v<value_kind, U> ||
                       is_nothrow_move_constructible_v<value_kind> ||
                       is_nothrow_move_constructible_v<E>),
                  int> = 0>
  constexpr expected &operator=(U &&value) {
    this->assign_value(static_cast<U &&>(value));
    return *this;
  }
  template <
      class G,
      enable_if_t<
          is_constructible_v<E, const G &> &&__is_assignable(E &, const G &) &&
              (has_no_value || is_nothrow_constructible_v<E, const G &> ||
               is_nothrow_move_constructible_v<value_kind> ||
               is_nothrow_move_constructible_v<E>),
          int> = 0>
  constexpr expected &operator=(const unexpected<G> &error) {
    this->assign_error(error.error());
    return *this;
  }
  template <class G,
            enable_if_t<is_constructible_v<E, G> &&__is_assignable(E &, G) &&
                            (has_no_value || is_nothrow_constructible_v<E, G> ||
                             is_nothrow_move_constructible_v<value_kind> ||
                             is_nothrow_move_constructible_v<E>),
                        int> = 0>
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
    return static_cast<conditional_t<has_no_value, void, value_kind &>>(
        this->room.value);
  }
  template <
      class U, class... Args,
      enable_if_t<!has_no_value &&
                      is_nothrow_constructible_v<
                          value_kind, std::initializer_list<U> &, Args...>,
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
    return static_cast<                                                        \
        conditional_t<has_no_value, void, value_kind __VA_ARGS__>>(            \
        this->room.value);                                                     \
  }                                                                            \
  constexpr conditional_t<has_no_value, void, value_kind __VA_ARGS__> value()  \
      __VA_ARGS__ {                                                            \
    if (!this->good) {                                                         \
      detail::raise<bad_expected_access<E>>(                                   \
          static_cast<conditional_t<is_lvalue_reference_v<E __VA_ARGS__>,      \
                                    const E &, E __VA_ARGS__>>(                \
              this->room.error));                                              \
    }                                                                          \
    return static_cast<                                                        \
        conditional_t<has_no_value, void, value_kind __VA_ARGS__>>(            \
        this->room.value);                                                     \
  }                                                                            \
  [[nodiscard]] constexpr E __VA_ARGS__ error() __VA_ARGS__ noexcept {         \
    HEADSTART_EXPECT(!this->good, "this expected has no error");               \
    return static_cast<E __VA_ARGS__>(this->room.error);                       \
  }                                                                            \
  /* Calls the function with the value. It has to give an expected. */         \
  template <class F, class G = E,                                              \
            enable_if_t<is_constructible_v<G, G __VA_ARGS__>, int> = 0>        \
  constexpr auto and_then(F &&f) __VA_ARGS__ {                                 \
    using result = remove_cvref_t<result_of<F, value_kind __VA_ARGS__>>;       \
    static_assert(detail::is_expected<result>,                                 \
                  "the function for and_then has to give an expected");        \
    return this->good                                                          \
               ? call(static_cast<F &&>(f),                                    \
                      static_cast<value_kind __VA_ARGS__>(this->room.value))   \
               : result(unexpect,                                              \
                        static_cast<E __VA_ARGS__>(this->room.error));         \
  }                                                                            \
  /* Calls the function with the error. It has to give an expected. */         \
  template <class F, class U = value_kind,                                     \
            enable_if_t<is_constructible_v<U, U __VA_ARGS__>, int> = 0>        \
  constexpr auto or_else(F &&f) __VA_ARGS__ {                                  \
    using result = remove_cvref_t<invoke_result_t<F, E __VA_ARGS__>>;          \
    static_assert(detail::is_expected<result>,                                 \
                  "the function for or_else has to give an expected");         \
    return this->good                                                          \
               ? keep_value<result>(                                           \
                     static_cast<value_kind __VA_ARGS__>(this->room.value))    \
               : detail::invoke(static_cast<F &&>(f),                          \
                                static_cast<E __VA_ARGS__>(this->room.error)); \
  }                                                                            \
  /* Makes an expected of what the function gives for the value. */            \
  template <class F, class G = E,                                              \
            enable_if_t<is_constructible_v<G, G __VA_ARGS__>, int> = 0>        \
  constexpr auto transform(F &&f) __VA_ARGS__ {                                \
    using result =                                                             \
        expected<remove_cv_t<result_of<F, value_kind __VA_ARGS__>>, E>;        \
    return this->good ? make_with<result>(static_cast<F &&>(f),                \
                                          static_cast<value_kind __VA_ARGS__>( \
                                              this->room.value))               \
                      : result(unexpect,                                       \
                               static_cast<E __VA_ARGS__>(this->room.error));  \
  }                                                                            \
  /* The same for the error. */                                                \
  template <class F, class U = value_kind,                                     \
            enable_if_t<is_constructible_v<U, U __VA_ARGS__>, int> = 0>        \
  constexpr auto transform_error(F &&f) __VA_ARGS__ {                          \
    using result =                                                             \
        expected<T, remove_cv_t<invoke_result_t<F, E __VA_ARGS__>>>;           \
    return this->good                                                          \
               ? keep_value<result>(                                           \
                     static_cast<value_kind __VA_ARGS__>(this->room.value))    \
               : result(detail::from_call{}, unexpect, static_cast<F &&>(f),   \
                        static_cast<E __VA_ARGS__>(this->room.error));         \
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

template <class T, class E, class U, class G>
[[nodiscard]] constexpr auto operator==(const expected<T, E> &a,
                                        const expected<U, G> &b)
    -> decltype(detail::truth(*a == *b) &&
                detail::truth(a.error() == b.error())) {
  if (a.has_value() != b.has_value()) {
    return false;
  }
  return a.has_value() ? detail::truth(*a == *b)
                       : detail::truth(a.error() == b.error());
}
template <class E, class G>
[[nodiscard]] constexpr auto operator==(const expected<void, E> &a,
                                        const expected<void, G> &b)
    -> decltype(detail::truth(a.error() == b.error())) {
  return a.has_value() == b.has_value() &&
         (a.has_value() || detail::truth(a.error() == b.error()));
}
template <class T, class E, class U,
          enable_if_t<!detail::is_expected<U> && !detail::is_unexpected<U> &&
                          !detail::is_void<T>,
                      int> = 0>
[[nodiscard]] constexpr auto operator==(const expected<T, E> &a, const U &b)
    -> decltype(detail::truth(*a == b)) {
  return a.has_value() && detail::truth(*a == b);
}
template <class T, class E, class G>
[[nodiscard]] constexpr auto operator==(const expected<T, E> &a,
                                        const unexpected<G> &b)
    -> decltype(detail::truth(a.error() == b.error())) {
  return !a.has_value() && detail::truth(a.error() == b.error());
}
#if !HEADSTART_SPACESHIP
template <class T, class E, class U,
          enable_if_t<!detail::is_expected<U>, int> = 0>
[[nodiscard]] constexpr auto operator==(const U &a, const expected<T, E> &b)
    -> decltype(b == a) {
  return b == a;
}
template <class T, class E, class U>
[[nodiscard]] constexpr auto operator!=(const expected<T, E> &a, const U &b)
    -> decltype(a == b) {
  return !(a == b);
}
template <class T, class E, class U,
          enable_if_t<!detail::is_expected<U>, int> = 0>
[[nodiscard]] constexpr auto operator!=(const U &a, const expected<T, E> &b)
    -> decltype(b == a) {
  return !(b == a);
}
#endif

} // namespace HEADSTART_ABI
} // namespace headstart

HEADSTART_EXTENSIONS_OFF

#endif

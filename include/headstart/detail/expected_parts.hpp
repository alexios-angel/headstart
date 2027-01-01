#ifndef HEADSTART_DETAIL_EXPECTED_PARTS_HPP
#define HEADSTART_DETAIL_EXPECTED_PARTS_HPP

#include "construct.hpp"
#include "invoke.hpp"
#include "raise.hpp"
#include "sequence.hpp"
#include "special_members.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What an expected is made of: the error, what value() throws, and the room
/// for one of two things.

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
    return detail::as_bool(a.error() == b.error());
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
  bad_expected_access(const bad_expected_access &) = default;
  bad_expected_access(bad_expected_access &&) = default;
  bad_expected_access &operator=(const bad_expected_access &) = default;
  bad_expected_access &operator=(bad_expected_access &&) = default;
  // GCC before version 13 finds it in a constant only if it has a body.
  // NOLINTNEXTLINE(modernize-use-equals-default)
  HEADSTART_CONSTEXPR20 ~bad_expected_access() override {}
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
  /// With the content of an expected of other types.
  template <class Other>
  constexpr expected_storage(from_other, Other &&other) : room(unmade{}) {
    if (other.good) {
      make(in_place, static_cast<Other &&>(other).room.value);
    } else {
      make(unexpect, static_cast<Other &&>(other).room.error);
    }
  }

  /// Begins a value or an error in a room that is empty.
  template <class Which, class... Args>
  constexpr void make([[maybe_unused]] Which which, Args &&...args) {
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

} // namespace HEADSTART_ABI
} // namespace headstart

HEADSTART_EXTENSIONS_OFF

#endif
